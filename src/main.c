/*
 * main.c - Point d'entrée.
 *
 *   ./breakout                 -> jeu jouable au clavier (mode humain)
 *   ./breakout --play          -> l'IA entraînée joue (fenêtre) ; flèches haut/bas = vitesse
 *   ./breakout --train         -> entraînement du DQN
 *
 * Plus tard : un mode --train / --ai branchera le DQN ici.
 */
#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "Game/game.h"
#include "Game/render.h"
#include "Game/input.h"
#include "entrainement.h"
#include "IA/evaluation.h"
#include "IA/reseau_neurones.h"
#include <math.h>

#define FRAME_MS        16      /* ~60 ticks par seconde */
#define HEADLESS_MAX_TICKS 20000
#define FRAMESKIP 4
#define VITESSE_MAX 32          /* nombre maximal de ticks de jeu par image affichée (mode --play) */

/* ------------------------------------------------------------------ */
/* Mode humain : sans argument                                        */
/* ------------------------------------------------------------------ */

static int run_human(void)
{
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        fprintf(stderr, "Erreur SDL_Init : %s\n", SDL_GetError());
        return 1;
    }
    Display display = {NULL, NULL};
    if (!render_init(&display)) {
        fprintf(stderr, "Erreur creation fenetre : %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    Game game;
    game_init(&game, 0);                /* 0 = pas de limite de temps */
    bool running = true, paused = false;

    while (running) {
        Uint32 frame_start = SDL_GetTicks();

        InputEvents ev = input_poll();
        if (ev.quit)    running = false;
        if (ev.restart) { game_init(&game, 0); paused = false; }
        if (ev.pause && game.status == GAME_PLAYING) paused = !paused;

        if (!paused && game.status == GAME_PLAYING)
            game_step(&game, input_get_action());

        render_draw(&display, &game, paused);

        Uint32 elapsed = SDL_GetTicks() - frame_start;
        if (elapsed < FRAME_MS) SDL_Delay(FRAME_MS - elapsed);
    }

    render_destroy(&display);
    SDL_Quit();
    return 0;
}

/* ------------------------------------------------------------------ */
//avec argument --train, on lance l'entraînement du DQN

static Action choisir_action_reseau(ReseauNeurones *reseau, const float etat[STATE_SIZE], float epsilon)
{
    if ((float)rand() / RAND_MAX < epsilon)          // exploration : action au hasard
        return (Action)(rand() % NB_SORTIES);
    propagation_avant(reseau, etat);                 // remplit reseau->X_sorties
    int best = 0;
    for (int i = 1; i < NB_SORTIES; i++)
        if (reseau->X_sorties[i] > reseau->X_sorties[best]) best = i;
    return (Action)best;
}

static int run_ai(void)
{
    static ReseauNeurones reseau;
    if (!charger_reseau(&reseau, "meilleur_reseau.bin")) {
        fprintf(stderr, "Fichier introuvable : lance d'abord --train\n");
        return 1;
    }
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
    fprintf(stderr, "Erreur SDL_Init : %s\n", SDL_GetError());
    return 1;
    }
    Display display = {NULL, NULL};
    if (!render_init(&display)) {
        fprintf(stderr, "Erreur creation fenetre : %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    Game game;
    game_init(&game, 0);//je mets pas de limite de temps pour le mode IA, sinon le jeu se termine avant que l'IA ait pu finir potentiellement
    Action action = ACTION_STAY;
    int tick = 0;
    int vitesse = 1;                 // ticks de jeu simulés par image affichée (1 = vitesse normale)
    bool haut_avant = false, bas_avant = false;   // état précédent des flèches, pour détecter un nouvel appui
    bool running = true, paused = false;

    printf("Vitesse x%d  (fleche haut : plus vite, fleche bas : plus lent)\n", vitesse);

    while (running) {
        Uint32 frame_start = SDL_GetTicks();

        InputEvents ev = input_poll();
        if (ev.quit)    running = false;
        if (ev.restart) { game_init(&game, 0); paused = false; tick = 0; }
        if (ev.pause && game.status == GAME_PLAYING) paused = !paused;

        // Réglage de la vitesse : un appui = x2 ou /2 (input_poll a déjà mis à jour l'état du clavier)
        const Uint8 *touches = SDL_GetKeyboardState(NULL);
        bool haut = touches[SDL_SCANCODE_UP], bas = touches[SDL_SCANCODE_DOWN];
        if (haut && !haut_avant && vitesse < VITESSE_MAX) { vitesse *= 2; printf("Vitesse x%d\n", vitesse); }
        if (bas  && !bas_avant  && vitesse > 1)           { vitesse /= 2; printf("Vitesse x%d\n", vitesse); }
        haut_avant = haut;
        bas_avant  = bas;

        // Simule 'vitesse' ticks avant de redessiner (le comportement du jeu et de l'IA ne change pas)
        for (int k = 0; k < vitesse && !paused && game.status == GAME_PLAYING; k++) {
            if (tick % FRAMESKIP == 0) {            // le réseau décide 1 tick sur 4
                float etat[STATE_SIZE];
                get_state(&game, etat);
                action = choisir_action_reseau(&reseau, etat, 0.05f);
            }
            game_step(&game, action);               // l'action est répétée entre deux décisions
            tick++;
        }

        render_draw(&display, &game, paused);
        Uint32 elapsed = SDL_GetTicks() - frame_start;
        if (elapsed < FRAME_MS) SDL_Delay(FRAME_MS - elapsed);
    }
    render_destroy(&display);
    SDL_Quit();
    return 0;
}

int main(int argc, char **argv)
{

    if (argc >= 2 && strcmp(argv[1], "--play") == 0) {
        srand((unsigned int)time(NULL));   // pour les actions aléatoires (epsilon)
        return run_ai();
    }

    /* ./breakout --eval [fichier.bin]  : lance tous les tests d'un coup (sans fenêtre) et affiche les résultats.
     * ./breakout --eval fichier.bin parties briques limite_ticks  : un seul test personnalisé. */
    if (argc >= 2 && strcmp(argv[1], "--eval") == 0) {
        const char *fichier = (argc >= 3) ? argv[2] : "meilleur_reseau.bin";
        if (argc >= 6)
            return evaluer_fichier(fichier, atoi(argv[3]), atoi(argv[4]), atoi(argv[5]), NULL);
        return evaluer_tout(fichier);
    }

    if (argc >= 2 && strcmp(argv[1], "--train") == 0) {
        srand((unsigned int)time(NULL));
        entrainer(10000); // Lancer l'entraînement du DQN avec 10 000 épisodes
        return 0;
    }
    return run_human();
}
