//1 épisode = 1 partie complète du jeu, de l'état initial jusqu'à un état terminal (victoire ou défaite)
#include "entrainement.h"
#include "courbe.h"

/* --- Hyperparamètres d'entraînement --- */
#define FRAMESKIP   4        /* une action est répétée sur 4 ticks de jeu */
#define TRAIN_EVERY 4        /* un mini-batch tous les 4 pas d'agent */
#define LR_BASE     0.002f   /* learning rate initial */
#define LR_TAU      1500.0f  /* lr(ep) = LR_BASE / (1 + ep / LR_TAU) */
#define LR_MIN      0.0005f  /* plancher : évite de figer l'apprentissage */
#define EVAL_EVERY  500      /* évaluation du réseau tous les 500 épisodes */
#define EVAL_GAMES  40       /* nombre de parties par évaluation */
#define EVAL_EPS    0.05f    /* epsilon pendant l'évaluation (le jeu est déterministe : eps=0 donnerait 40 fois la même partie) */
#define TIMEOUT 20000   /* nombre maximal d'épisodes d'entraînement */
#include "IA/dqn.h"
#include "IA/environnement.h"

#include <string.h>
#include <time.h>
#include <stdio.h>

/* Joue nb_parties parties SANS apprendre, avec une petite exploration EVAL_EPS.
   Renvoie le score moyen et écrit le taux de victoire (%). */
static float evaluer(DQN *dqn, int nb_parties, float *taux_victoire){
    float eps_sauvegarde = dqn->epsilon;
    int victoires = 0;
    float score_total = 0.0f;
    for (int p = 0; p < nb_parties; p++){
        Game g;
        float etat[STATE_SIZE];
        game_init(&g, TIMEOUT);
        get_state(&g, etat);
        bool fini = false;
        while (!fini){
            dqn->epsilon = EVAL_EPS;            // choisir_action lit dqn->epsilon
            Action a;
            choisir_action(dqn, etat, &a);
            StepResult r = appliquer_action(&g, a);
            for (int k = 1; k < FRAMESKIP && !r.done; k++) r = appliquer_action(&g, a);
            fini = r.done;
            get_state(&g, etat);
        }
        score_total += g.score;
        if (g.status == GAME_WON) victoires++;
    }
    dqn->epsilon = eps_sauvegarde;
    *taux_victoire = 100.0f * victoires / nb_parties;
    return score_total / nb_parties;
}

void entrainer(int nb_episodes){
    clock_t debut = clock();

    int total_score = 0;
    int total_briques = 0;
    int total_victoires = 0;
    int total_vies = 0;
    int episodes_comptes = 0;

    int total_actions_gauche = 0;
    int total_actions_immobile = 0;
    int total_actions_droite = 0;

    int total_rebonds = 0;
    int total_iterations = 0;
    unsigned long long iterations_globales = 0;

    DQN dqn;
    ReseauNeurones meilleur_reseau;   // copie du meilleur réseau vu pendant l'entraînement
    float meilleur_score = -1.0f;
    int meilleur_episode = 0;
    Game jeu;
    Experience experience;
    // Initialisation du DQN et de la mémoire d'expériences
    initialiser_dqn(&dqn);

    for (int episode = 0; episode < nb_episodes; episode++) {
        float etat[STATE_SIZE];
        float lr = LR_BASE / (1.0f + episode / LR_TAU); // décroissance du learning rate
        if (lr < LR_MIN) lr = LR_MIN;
        dqn.reseau_principal.eps = lr;
        game_init(&jeu, TIMEOUT); // Réinitialisation du jeu pour un nouvel épisode
        get_state(&jeu, etat); // Récupération de l'état initial du jeu

        bool termine = false;
        int briques_detruites_episode = 0;
        while (!termine) {
            total_iterations++;
            iterations_globales++;

            mise_a_jour_epsilon(&dqn, iterations_globales);

            Action action;
            choisir_action(&dqn, etat, &action);

            //je regarde les actions choisies : 
            switch (action) {
                case ACTION_LEFT:
                    total_actions_gauche++;
                    break;

                case ACTION_STAY:
                    total_actions_immobile++;
                    break;

                case ACTION_RIGHT:
                    total_actions_droite++;
                    break;
            }

            float nouvel_etat[STATE_SIZE];
            StepResult resultat = appliquer_action(&jeu, action);
            for (int k = 1; k < FRAMESKIP && !resultat.done; k++) {
                StepResult r2 = appliquer_action(&jeu, action);
                resultat.reward += r2.reward; resultat.bricks_destroyed += r2.bricks_destroyed;
                resultat.done = r2.done; resultat.life_lost |= r2.life_lost;
            }
            briques_detruites_episode += resultat.bricks_destroyed;
            get_state(&jeu, nouvel_etat);
            termine = resultat.done;//pour savoir si l'épisode est terminé (victoire ou défaite)

            // Stocker l'expérience dans la mémoire --> définition des éléments de l'expérience
            memcpy(experience.etat, etat, sizeof(float) * STATE_SIZE);
            memcpy(experience.nouvel_etat, nouvel_etat, sizeof(float) * STATE_SIZE);

            experience.action = action;
            experience.reward = resultat.reward;
            experience.terminee = resultat.done && (jeu.status != GAME_TIMEOUT); // un timeout n'est pas une vraie fin de partie

            // Stocker l'expérience dans la mémoire
            ajouter_experience(&dqn.memoire_experiences, &experience);

            // Apprentissage PENDANT l'épisode : un mini-batch de 32 tous les 4 pas de jeu
            if (iterations_globales % TRAIN_EVERY == 0) {
                entrainer_dqn(&dqn, 32);
            }
            // Mettre à jour l'état actuel
            memcpy(etat, nouvel_etat, sizeof(float) * STATE_SIZE);
        }
        total_score += jeu.score;
        total_briques += briques_detruites_episode;
        total_vies += jeu.lives;
        if (jeu.status == GAME_WON) {
            total_victoires++;
        }
        episodes_comptes++;
        total_rebonds += jeu.paddle_bounces;
        // Après chaque épisode, entraîner le DQN avec un échantillon d'expériences
        //mise_a_jour_epsilon(&dqn, iterations_globales); // Décroissance de epsilon après chaque épisode

        // Évaluation périodique + sauvegarde du meilleur réseau
        if ((episode + 1) % EVAL_EVERY == 0) {
            float taux;
            float score = evaluer(&dqn, EVAL_GAMES, &taux);
            float critere = score;
            printf("[EVAL ep %d] score moyen %.1f | victoires %.1f %%%s\n", episode + 1, score, taux,
                   critere > meilleur_score ? "  <- meilleur, sauvegarde" : "");
            if (critere > meilleur_score) {
                meilleur_score = critere;
                meilleur_episode = episode + 1;
                meilleur_reseau = dqn.reseau_principal;
            }
            courbe_ajouter(episode + 1, score, taux);     
        }

        // Affichage de la progression tous les 1000 épisodes
        if ((episode + 1) % 1000 == 0 || episode == nb_episodes - 1) {
            afficher_progression(episode + 1, nb_episodes, total_score, total_briques, total_victoires, total_vies, episodes_comptes, &dqn, debut, total_actions_gauche, total_actions_immobile, total_actions_droite, total_rebonds, total_iterations);
            // Réinitialisation des compteurs pour le prochain affichage
            total_score = 0;
            total_briques = 0;
            total_victoires = 0;
            total_vies = 0;
            episodes_comptes = 0;
            total_rebonds = 0;
            total_iterations = 0;
        }
    }

    // Évaluation finale : réseau final vs meilleur réseau (100 parties chacun)
    {
        float t_fin, t_best;
        float s_fin = evaluer(&dqn, 100, &t_fin);
        dqn.reseau_principal = meilleur_reseau;
        float s_best = evaluer(&dqn, 100, &t_best);     
        printf("\n===== EVALUATION FINALE (100 parties, epsilon = %.2f) =====\n", EVAL_EPS);
        printf("Reseau final            : score moyen %.1f | victoires %.1f %%\n", s_fin, t_fin);
        printf("Meilleur reseau (ep %d) : score moyen %.1f | victoires %.1f %%\n", meilleur_episode, s_best, t_best);
    }
    // Évaluation du réseau entraîné
    dqn.epsilon = 0.0f;
    if (sauvegarder_reseau(&meilleur_reseau, "meilleur_reseau.bin"))
        printf("Meilleur reseau (partie %d) enregistre dans meilleur_reseau.bin\n", meilleur_episode);
    else
        fprintf(stderr, "Erreur : ecriture de meilleur_reseau.bin impossible\n");
    courbe_tracer("courbe_apprentissage.png", nb_episodes, meilleur_episode, EVAL_GAMES);   
    liberer_memoire(&dqn.memoire_experiences);//libération de la mémoire après l'entraînement
}

//suivi de la progression de l'entraînement
void afficher_progression(
    int episode,
    int nb_episodes,
    int total_score,
    int total_briques,
    int total_victoires,
    int total_vies,
    int episodes_comptes,
    const DQN *dqn,
    clock_t debut,
    int total_actions_gauche,
    int total_actions_immobile,
    int total_actions_droite,
    int total_rebonds,
    int total_iterations
) {
    double temps_ecoule = (double)(clock() - debut) / CLOCKS_PER_SEC;

    float score_moyen = (float)total_score / episodes_comptes;
    float briques_moyennes = (float)total_briques / episodes_comptes;
    float taux_victoire = (float)total_victoires / episodes_comptes * 100.0f;
    float vies_moyennes = (float)total_vies / episodes_comptes;
    float moyenne_rebonds = (float)total_rebonds / episodes_comptes;

    printf("\n========== PROGRESSION ==========\n");
    printf("Episodes : %d / %d\n", episode, nb_episodes);
    printf("Score moyen : %.2f\n", score_moyen);
    printf("Briques detruites en moyenne : %.2f\n", briques_moyennes);
    printf("Taux de victoire : %.2f %%\n", taux_victoire);
    printf("Vies restantes en moyenne : %.2f\n", vies_moyennes);
    printf("Epsilon : %.4f\n", dqn->epsilon);
    printf("Temps ecoule : %.2f secondes\n", temps_ecoule);
    printf("Actions gauche : %d\n", total_actions_gauche);
    printf("Actions immobile : %d\n", total_actions_immobile);
    printf("Actions droite : %d\n", total_actions_droite);
    printf("Rebonds sur la raquette : %d (moyenne par episode : %.2f)\n", total_rebonds, moyenne_rebonds);
    printf("Iterations totales : %d (moyenne par episode : %.2f)\n", total_iterations, (float)total_iterations / episodes_comptes);
    printf("=================================\n");

    fflush(stdout);
}