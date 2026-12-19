#ifndef ENVIRONMENT_H
#define ENVIRONMENT_H

#include "../Game/game.h"

void get_state(const Game *g, float etat[STATE_SIZE]);
StepResult appliquer_action(Game *g, int action);

#endif