/*
 * render.h - Affichage SDL2 (aucune logique de jeu ici).
 */
#ifndef RENDER_H
#define RENDER_H

#include <SDL2/SDL.h>
#include <stdbool.h>
#include "game.h"

typedef struct {
    SDL_Window   *window;
    SDL_Renderer *renderer;
} Display;

bool render_init(Display *d);
/* Dessine l'état du jeu. 'paused' ajoute simplement une indication. */
void render_draw(Display *d, const Game *g, bool paused);
void render_destroy(Display *d);

#endif /* RENDER_H */
