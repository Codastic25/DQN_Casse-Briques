#ifndef DQN_H
#define DQN_H

#include "reseau_neurones.h"
#include "memoire_experiences.h"

typedef struct {
    ReseauNeurones reseau_principal;
    ReseauNeurones reseau_cible;
    float gamma; //facteur de discount --> importance des récompenses futures par rapport aux récompenses immédiates
    Memoire memoire_experiences;
    float epsilon; //probabilité d'exploration
    float epsilon_min; //valeur minimale de epsilon
    float epsilon_decay; //facteur de décroissance de epsilon
    int compteur_synchronisation; //compteur pour savoir quand mettre à jour le réseau cible
} DQN;

void synchroniser_reseau_cible(DQN *dqn);
void initialiser_dqn(DQN *dqn);
void choisir_action(DQN *dqn, const float etat[STATE_SIZE], Action * action);
void calculer_Q_values(DQN *dqn, const float etat[STATE_SIZE], float Q_values[NB_SORTIES]);
void calculer_Q_values_cible(DQN *dqn, const float etat[STATE_SIZE], float Q_values[NB_SORTIES]);
void entrainer_dqn(DQN *dqn, int taille_echantillon);
void mise_a_jour_epsilon(DQN *dqn, unsigned long long iterations);
#endif