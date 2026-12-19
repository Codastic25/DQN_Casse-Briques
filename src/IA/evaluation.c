/*
 * evaluation.c - Test d'un réseau enregistré (.bin) sur un grand nombre de parties, sans fenêtre.
 *
 * Mêmes conditions que l'évaluation faite pendant l'entraînement : réseau gelé (aucun apprentissage),
 * epsilon = 0.05 (le jeu est déterministe : avec 0 on rejouerait toujours la même partie), une action
 * répétée sur FRAMESKIP ticks. Graine du hasard fixe : deux lancements donnent exactement les mêmes résultats.
 */
#include "evaluation.h"
#include "../Game/game.h"
#include "environnement.h"
#include "reseau_neurones.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define EVAL_FRAMESKIP 4        /* doit rester égal au FRAMESKIP de l'entraînement */
#define EVAL_EPS       0.05f
#define EVAL_GRAINE    12345u

/* Réglages de la série de tests lancée par "--eval fichier.bin" (evaluer_tout) */
#define PARTIES_TESTS      1000
#define TICKS_LIMITE_TESTS 20000

/* Action choisie par le réseau (ou au hasard avec la probabilité epsilon). */
static Action choisir_action_eval(ReseauNeurones *reseau, const float etat[STATE_SIZE])
{
    if ((float)rand() / RAND_MAX < EVAL_EPS)
        return (Action)(rand() % NB_SORTIES);
    propagation_avant(reseau, etat);
    int best = 0;
    for (int i = 1; i < NB_SORTIES; i++)
        if (reseau->X_sorties[i] > reseau->X_sorties[best]) best = i;
    return (Action)best;
}

/* Ne garde que nb_briques briques : celles dont l'indice (ligne * BRICK_COLS + colonne) est position, position+1, ... */
static void garder_briques(Game *g, int nb_briques, int position)
{
    for (int r = 0; r < BRICK_ROWS; r++)
        for (int c = 0; c < BRICK_COLS; c++)
            g->bricks[r][c] = false;
    for (int k = 0; k < nb_briques; k++) {
        int idx = (position + k) % BRICK_TOTAL;
        g->bricks[idx / BRICK_COLS][idx % BRICK_COLS] = true;
    }
    g->bricks_remaining = nb_briques;
}

/* Demi-largeur de l'intervalle de confiance à 95 % d'une proportion, en points de pourcentage. */
static double marge(double p, int n)
{
    return 196.0 * sqrt(p * (1.0 - p) / n);
}

int evaluer_fichier(const char *chemin, int nb_parties, int nb_briques, int timeout, double *taux_victoire)
{
    if (nb_parties < 1 || nb_briques < 1 || nb_briques > BRICK_TOTAL || timeout < 1) {
        fprintf(stderr, "Parametres invalides (parties >= 1, 1 <= briques <= %d, timeout >= 1)\n", BRICK_TOTAL);
        return 1;
    }
    static ReseauNeurones reseau;
    if (!charger_reseau(&reseau, chemin)) {
        fprintf(stderr, "Impossible de charger %s\n", chemin);
        return 1;
    }
    srand(EVAL_GRAINE);

    int victoires = 0, defaites = 0, timeouts = 0;
    long long somme_score = 0, somme_vies = 0, somme_ticks = 0, somme_restantes_non_gagnees = 0;
    int bins[BRICK_TOTAL / 10 + 1] = {0};          /* briques détruites : 0-9, 10-19, ... 40-49, puis la case des victoires */
    int parties_pos[BRICK_TOTAL] = {0}, victoires_pos[BRICK_TOTAL] = {0};
    int non_gagnees = 0;

    for (int p = 0; p < nb_parties; p++) {
        Game g;
        game_init(&g, timeout);
        int position = p % BRICK_TOTAL;
        if (nb_briques < BRICK_TOTAL) garder_briques(&g, nb_briques, position);

        float etat[STATE_SIZE];
        get_state(&g, etat);
        bool fini = false;
        while (!fini) {
            Action a = choisir_action_eval(&reseau, etat);
            StepResult r = appliquer_action(&g, a);
            for (int k = 1; k < EVAL_FRAMESKIP && !r.done; k++) r = appliquer_action(&g, a);
            fini = r.done;
            get_state(&g, etat);
        }

        int detruites = nb_briques - g.bricks_remaining;
        somme_score += g.score;
        somme_vies  += g.lives;
        somme_ticks += g.ticks;
        parties_pos[position]++;
        if (g.status == GAME_WON) { victoires++; victoires_pos[position]++; }
        else {
            if (g.status == GAME_LOST) defaites++; else timeouts++;
            non_gagnees++;
            somme_restantes_non_gagnees += g.bricks_remaining;
        }
        if (nb_briques == BRICK_TOTAL) bins[g.status == GAME_WON ? BRICK_TOTAL / 10 : detruites / 10]++;
    }

    double pv = (double)victoires / nb_parties;
    if (taux_victoire) *taux_victoire = 100.0 * pv;
    printf("\n================ EVALUATION de %s ================\n", chemin);
    printf("Parties : %d | briques au depart : %d | epsilon : %.2f | limite : %d ticks | graine : %u\n",
           nb_parties, nb_briques, EVAL_EPS, timeout, EVAL_GRAINE);
    printf("--------------------------------------------------------------\n");
    printf("Victoires        : %5d  (%5.1f %%  +/- %.1f)\n", victoires, 100.0 * pv, marge(pv, nb_parties));
    printf("Defaites         : %5d  (%5.1f %%)   les 3 vies perdues\n", defaites, 100.0 * defaites / nb_parties);
    printf("Temps ecoule     : %5d  (%5.1f %%)   limite de ticks atteinte\n", timeouts, 100.0 * timeouts / nb_parties);
    printf("--------------------------------------------------------------\n");
    printf("Score moyen                : %.1f / %d\n", (double)somme_score / nb_parties, nb_briques * POINTS_PER_BRICK);
    printf("Briques detruites (moyenne): %.2f / %d\n", (double)somme_score / POINTS_PER_BRICK / nb_parties, nb_briques);
    printf("Vies restantes (moyenne)   : %.2f / %d\n", (double)somme_vies / nb_parties, START_LIVES);
    printf("Duree moyenne d'une partie : %.0f ticks (%.1f s de jeu a 60 ticks/s)\n",
           (double)somme_ticks / nb_parties, (double)somme_ticks / nb_parties / 60.0);
    if (non_gagnees > 0)
        printf("Parties non gagnees        : %d, avec en moyenne %.2f brique(s) restante(s)\n",
               non_gagnees, (double)somme_restantes_non_gagnees / non_gagnees);

    if (nb_briques == BRICK_TOTAL) {
        printf("--------------------------------------------------------------\n");
        printf("Repartition des parties selon les briques detruites :\n");
        for (int i = 0; i <= BRICK_TOTAL / 10; i++) {
            if (i < BRICK_TOTAL / 10) printf("  %2d-%2d briques : ", i * 10, i * 10 + 9);
            else                       printf("  victoire (%d) : ", BRICK_TOTAL);
            int barre = (int)(50.0 * bins[i] / nb_parties + 0.5);
            for (int k = 0; k < barre; k++) putchar('#');
            printf(" %d (%.1f %%)\n", bins[i], 100.0 * bins[i] / nb_parties);
        }
    } else if (nb_briques == 1) {
        printf("--------------------------------------------------------------\n");
        printf("Taux de victoire selon la position de la brique (%d parties par case) :\n", nb_parties / BRICK_TOTAL);
        printf("          ");
        for (int c = 0; c < BRICK_COLS; c++) printf(" col%-2d", c + 1);
        printf("\n");
        for (int r = 0; r < BRICK_ROWS; r++) {
            printf("  ligne %d :", r + 1);
            for (int c = 0; c < BRICK_COLS; c++) {
                int i = r * BRICK_COLS + c;
                if (parties_pos[i] > 0) printf(" %4.0f%%", 100.0 * victoires_pos[i] / parties_pos[i]);
                else                    printf("    - ");
            }
            printf("\n");
        }
        printf("Par colonne :");
        for (int c = 0; c < BRICK_COLS; c++) {
            int n = 0, v = 0;
            for (int r = 0; r < BRICK_ROWS; r++) { n += parties_pos[r * BRICK_COLS + c]; v += victoires_pos[r * BRICK_COLS + c]; }
            printf(" %4.0f%%", n ? 100.0 * v / n : 0.0);
        }
        printf("\nPar ligne   :");
        for (int r = 0; r < BRICK_ROWS; r++) {
            int n = 0, v = 0;
            for (int c = 0; c < BRICK_COLS; c++) { n += parties_pos[r * BRICK_COLS + c]; v += victoires_pos[r * BRICK_COLS + c]; }
            printf(" %4.0f%%", n ? 100.0 * v / n : 0.0);
        }
        printf("\n");
    }
    printf("==============================================================\n");
    return 0;
}

int evaluer_tout(const char *chemin)
{
    double v_normal = 0.0, v_une_brique = 0.0;

    printf("\n######## TEST 1/2 : %d parties normales (%d briques) ########", PARTIES_TESTS, BRICK_TOTAL);
    if (evaluer_fichier(chemin, PARTIES_TESTS, BRICK_TOTAL, TICKS_LIMITE_TESTS, &v_normal) != 0) return 1;

    printf("\n######## TEST 2/2 : %d parties avec 1 seule brique ########", PARTIES_TESTS);
    if (evaluer_fichier(chemin, PARTIES_TESTS, 1, TICKS_LIMITE_TESTS, &v_une_brique) != 0) return 1;

    printf("\n================ RECAPITULATIF (%s) ================\n", chemin);
    printf("Limite : %d ticks par partie | %d parties par test | epsilon %.2f\n", TICKS_LIMITE_TESTS, PARTIES_TESTS, EVAL_EPS);
    printf("  Test 1 - %2d briques : %5.1f %% de victoires\n", BRICK_TOTAL, v_normal);
    printf("  Test 2 -  1 brique  : %5.1f %% de victoires\n", v_une_brique);
    printf("==========================================================\n");
    return 0;
}
