//composant principal de l'IA, qui orchestre les autres composants soit : envronnement, réseau de neurones et mémoire d'expériences
//utilise le réseau de neurones pour apprendre à jouer au jeu

#include "dqn.h"
#include <stdlib.h>
#include <stdio.h>
#include <math.h>

#define SYNC_BATCHS 125     /* synchro du réseau cible : tous les 125 mini-batchs */
#define EPS_STEPS   250000  /* durée de décroissance de epsilon (en pas d'agent) */
#define ECHELLE_RECOMPENSE 0.1f /* récompenses (±100) ramenées à ±10 */

void initialiser_dqn(DQN *dqn){
    initialisation_reseau(&dqn->reseau_principal);
    copier_reseau(&dqn->reseau_principal, &dqn->reseau_cible);
    initialiser_memoire(&dqn->memoire_experiences, 300000); //capacité max de la mémoire d'expériences

    // Initialisation des paramètres du DQN
    dqn->gamma = 0.99f;
    dqn->epsilon = 1.0f;
    dqn->epsilon_min = 0.05f;
    //dqn->epsilon_decay = 0.995f;
    dqn->compteur_synchronisation = 0;
}

void synchroniser_reseau_cible(DQN *dqn){
    copier_reseau(&dqn->reseau_principal, &dqn->reseau_cible);
}

/*
Exploration : choisir une action aléatoire.
Exploitation : utiliser le réseau principal pour choisir l'action ayant la meilleure Q-value.
*/
void choisir_action(DQN *dqn, const float etat[STATE_SIZE], Action * action){
    //décider si on explore ou on exploite
    float random_value = (float)rand() / RAND_MAX;
    if (random_value < dqn->epsilon) {
        // Exploration : choisir une action aléatoire
        *action = (Action)(rand() % NB_SORTIES);
    } else {
        // Exploitation : choisir l'action avec la meilleure Q-value
        float Q_values[NB_SORTIES];
        calculer_Q_values(dqn, etat, Q_values);

        int best_action_index = 0;
        for (int i = 1; i < NB_SORTIES; i++) {
            if (!isfinite(Q_values[best_action_index]) || Q_values[i] > Q_values[best_action_index]) {
                best_action_index = i;
            }   
        }
        *action = (Action)best_action_index;
    }
}


void calculer_Q_values(DQN *dqn, const float etat[STATE_SIZE], float Q_values[NB_SORTIES]){
    propagation_avant(&dqn->reseau_principal, etat);
    for (int i = 0; i < NB_SORTIES; i++){
        Q_values[i] = dqn->reseau_principal.X_sorties[i];
    }
}

void calculer_Q_values_cible(DQN *dqn, const float etat[STATE_SIZE], float Q_values[NB_SORTIES]){
    propagation_avant(&dqn->reseau_cible, etat);
    for (int i = 0; i < NB_SORTIES; i++){
        Q_values[i] = dqn->reseau_cible.X_sorties[i];
    }
}

void entrainer_dqn(DQN *dqn, int taille_echantillon){

    if (taille_echantillon > dqn->memoire_experiences.nb_experiences_stockees) {
        taille_echantillon = dqn->memoire_experiences.nb_experiences_stockees;
    }
    if (taille_echantillon <= 0 || dqn->memoire_experiences.nb_experiences_stockees <= 0) {
        return; // Pas assez d'expériences pour l'entraînement
    }

    //tableau temporaire pour stocker les expériences échantillonnées
    Experience *experiences = malloc(taille_echantillon * sizeof(Experience));

    if (experiences == NULL) {
        return; // Allocation échouée
    }
    
    echantillonner_experiences(&dqn->memoire_experiences, experiences, taille_echantillon);

    // Boucle sur chaque expérience échantillonnée pour entraîner le réseau principal
    for (int i = 0; i < taille_echantillon; i++) {
        propagation_avant(&dqn->reseau_principal, experiences[i].etat);
        float target;

        if (experiences[i].terminee == false){
            float Q_values_cibles[NB_SORTIES];
            calculer_Q_values_cible(dqn, experiences[i].nouvel_etat, Q_values_cibles);

            //cherchons la Q-value maximale pour l'état suivant
            float max_Q = Q_values_cibles[0];
            for (int j = 1; j < NB_SORTIES; j++) {
                if (Q_values_cibles[j] > max_Q) {
                    max_Q = Q_values_cibles[j];
                }
            }

            target = experiences[i].reward * ECHELLE_RECOMPENSE + dqn->gamma * max_Q;
        }
        else{
            target = experiences[i].reward * ECHELLE_RECOMPENSE;
        }
        
        delta_sortie(&dqn->reseau_principal, experiences[i].action, target);
        delta_caches_second(&dqn->reseau_principal);
        delta_caches_premier(&dqn->reseau_principal);
        maj_des_poids(&dqn->reseau_principal, experiences[i].etat);

    }
    dqn->compteur_synchronisation++;
    if (dqn->compteur_synchronisation >= SYNC_BATCHS) {
        synchroniser_reseau_cible(dqn);
        dqn->compteur_synchronisation = 0;
    }
    free(experiences);
}

//diminue la probabilité d'exploration epsilon après chaque épisode, jusqu'à atteindre une valeur minimale
void mise_a_jour_epsilon(DQN *dqn, unsigned long long iterations){
    const unsigned long long duree_decroissance = EPS_STEPS;

    float progression = (float)iterations / (float)duree_decroissance;

    if (progression > 1.0f) {
        progression = 1.0f;
    }

    dqn->epsilon = 1.0f - progression * (1.0f - dqn->epsilon_min);

    if (dqn->epsilon < dqn->epsilon_min) {
        dqn->epsilon = dqn->epsilon_min;
    }
}