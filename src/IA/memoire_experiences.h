#ifndef MEMOIRE_H
#define MEMOIRE_H

#include "../Game/game.h"

typedef struct {
    float etat[STATE_SIZE];
    float nouvel_etat[STATE_SIZE];
    float reward;
    Action action;
    bool terminee;
} Experience;

typedef struct {
    Experience *tab_experiences;
    int nb_experiences_stockees;
    int  capacite_max;
    int  indice_prochaine_experience;
} Memoire;

void initialiser_memoire(Memoire *memoire, int capacite_max);
void ajouter_experience(Memoire *memoire, const Experience *experience);
void echantillonner_experiences(const Memoire *memoire, Experience *experiences, int nb_experiences);
void liberer_memoire(Memoire *memoire);

#endif