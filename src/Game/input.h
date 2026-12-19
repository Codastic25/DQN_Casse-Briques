/*
 * input.h - Clavier -> action (contrôleur "humain").
 * Le futur contrôleur DQN produira lui aussi un Action.
 */
#ifndef INPUT_H
#define INPUT_H

#include <stdbool.h>
#include "game.h"

/* Evénements ponctuels (pas des actions de jeu) */
typedef struct {
    bool quit;      /* fermeture fenêtre ou Echap */
    bool restart;   /* touche R */
    bool pause;     /* touche P ou Espace */
} InputEvents;

/* Traite la file d'événements SDL. A appeler une fois par frame. */
InputEvents input_poll(void);

/* Action courante selon les touches maintenues :
 * flèches gauche/droite, ou touches A/D (position physique : Q/D sur AZERTY). */
Action input_get_action(void);

#endif /* INPUT_H */
