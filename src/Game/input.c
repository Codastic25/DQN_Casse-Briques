/*
 * input.c - Lecture du clavier avec SDL2.
 */
#include "input.h"
#include <SDL2/SDL.h>

InputEvents input_poll(void)
{
    InputEvents ev = {false, false, false};
    SDL_Event e;

    while (SDL_PollEvent(&e)) {
        if (e.type == SDL_QUIT) {
            ev.quit = true;
        } else if (e.type == SDL_KEYDOWN && !e.key.repeat) {
            switch (e.key.keysym.scancode) {
                case SDL_SCANCODE_ESCAPE: ev.quit = true;    break;
                case SDL_SCANCODE_R:      ev.restart = true; break;
                case SDL_SCANCODE_P:
                case SDL_SCANCODE_SPACE:  ev.pause = true;   break;
                default: break;
            }
        }
    }
    return ev;
}

Action input_get_action(void)
{
    const Uint8 *keys = SDL_GetKeyboardState(NULL);
    bool left  = keys[SDL_SCANCODE_LEFT]  || keys[SDL_SCANCODE_A];
    bool right = keys[SDL_SCANCODE_RIGHT] || keys[SDL_SCANCODE_D];

    if (left && !right) return ACTION_LEFT;
    if (right && !left) return ACTION_RIGHT;
    return ACTION_STAY;
}
