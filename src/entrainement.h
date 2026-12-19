#ifndef ENTRAINEMENT_H
#define ENTRAINEMENT_H

#include "IA/dqn.h"
#include "IA/environnement.h"
#include <time.h>

void entrainer(int nb_episodes);
void afficher_progression(int episode, int nb_episodes, int total_score, int total_briques,
                          int total_victoires, int total_vies, int episodes_comptes, const DQN *dqn,
                          clock_t debut, int total_actions_gauche, int total_actions_immobile,
                          int total_actions_droite, int total_rebonds, int total_iterations);

#endif