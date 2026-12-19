/*
 * game.h - Moteur du casse-brique (AUCUNE dépendance à SDL).
 *
 * Ce module simule le jeu. Il est utilisé tel quel :
 *   - par le mode humain (avec rendu SDL2),
 *   - par le mode headless (tests, puis entraînement du DQN).
 *
 * Interface de type "environnement RL" :
 *   game_init()      ~ reset()
 *   game_step()      ~ step(action) -> (récompense, done)
 *   game_get_state() ~ observation normalisée (8 valeurs)
 */
#ifndef GAME_H
#define GAME_H

#include <stdbool.h>

/* ---------- Dimensions du terrain (en pixels logiques) ---------- */
#define FIELD_W          960
#define FIELD_H          720

/* ---------- Raquette ---------- */
#define PADDLE_W        120
#define PADDLE_H        18
#define PADDLE_Y        660     /* ordonnée du bord haut de la raquette */
#define PADDLE_SPEED    10.5f    /* pixels par tick */

/* ---------- Balle (traitée comme un carré de côté 2*BALL_RADIUS) ---------- */
#define BALL_RADIUS     8
#define BALL_SPEED      7.5f    /* norme constante de la vitesse */
#define LAUNCH_VX       4.5f    /* départ fixe : vers le haut-droite */
#define LAUNCH_VY      -6.0f    /* (3,4,5) => norme = BALL_SPEED     */
#define MAX_BOUNCE_ANGLE 1.047f /* ~60° : angle max de rebond sur la raquette */
#define SERVE_DELAY     45      /* ticks d'attente avant chaque lancement */

/* ---------- Briques ---------- */
#define BRICK_ROWS      5
#define BRICK_COLS      10
#define BRICK_W         90
#define BRICK_H         30
#define BRICK_OFFSET_X  ((FIELD_W - BRICK_COLS * BRICK_W) / 2)
#define BRICK_OFFSET_Y  75
#define BRICK_TOTAL     (BRICK_ROWS * BRICK_COLS)

/* ---------- Règles ---------- */
#define START_LIVES     3
#define POINTS_PER_BRICK 10

/* ---------- Récompenses (tableau 2.3 du sujet) ---------- */
#define REWARD_BRICK    10.0f
#define REWARD_LIFE_LOST (-5.0f)
#define REWARD_WIN      100.0f
#define REWARD_GAME_OVER (-100.0f)  /* remplace REWARD_LIFE_LOST sur la dernière vie */
#define REWARD_STEP     (-0.1f)
#define REWARD_SHAPING  0.5f    /* récompense dense : se rapprocher de la balle qui descend */

#define STATE_SIZE      8       /* taille du vecteur d'état pour le réseau */

/* Actions possibles (mêmes indices que les 3 sorties du réseau) */
typedef enum {
    ACTION_LEFT  = 0,
    ACTION_STAY  = 1,
    ACTION_RIGHT = 2
} Action;

typedef enum {
    GAME_PLAYING = 0,
    GAME_WON,
    GAME_LOST,
    GAME_TIMEOUT        /* limite de ticks atteinte (utile pour l'IA) */
} GameStatus;

/* Etat complet du jeu */
typedef struct {
    float ball_x, ball_y;       /* centre de la balle */
    float ball_vx, ball_vy;
    float paddle_x;             /* bord gauche de la raquette */
    bool  bricks[BRICK_ROWS][BRICK_COLS];
    int   bricks_remaining;
    int   score;
    int   lives;
    int   serve_timer;          /* >0 : la balle attend sur la raquette */
    int   ticks;                /* nombre de ticks depuis le début de la partie */
    int   max_ticks;            /* 0 = illimité */
    GameStatus status;
    int paddle_bounces;          /* nombre de rebonds sur la raquette (pour le débogage) */
    int iterations;              /* nombre d'itérations du jeu (pour le débogage) */
} Game;

/* Résultat d'un tick, renvoyé par game_step */
typedef struct {
    float reward;
    bool  done;
    int   bricks_destroyed;
    bool  life_lost;
} StepResult;

/* Réinitialise la partie. max_ticks = 0 pour une durée illimitée. */
void game_init(Game *g, int max_ticks);

/* Avance le jeu d'un tick avec l'action choisie. */
StepResult game_step(Game *g, Action action);

/* Remplit out[STATE_SIZE] : x_ball, y_ball, vx_ball, vy_ball,
 * paddle_x, bricks_remaining, score, lives.
 * Positions/compteurs dans [0,1], vitesses dans [-1,1]. */
void game_get_state(const Game *g, float out[STATE_SIZE]);

#endif /* GAME_H */
