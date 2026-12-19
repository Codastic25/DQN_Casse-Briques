//système de replay memory
//conserve les expériences passées de l'IA pour les réutiliser plus tard pour l'apprentissage

#include <stdlib.h>
#include <time.h>
#include "memoire_experiences.h"

void initialiser_memoire(Memoire *memoire, int capacite_max){
    memoire->tab_experiences = malloc(capacite_max * sizeof(Experience));
    if (memoire->tab_experiences == NULL) {
        // Gestion de l'erreur d'allocation mémoire
        exit(EXIT_FAILURE);
    }
    memoire->nb_experiences_stockees = 0;
    memoire->capacite_max = capacite_max;
    memoire->indice_prochaine_experience = 0;
}

void ajouter_experience(Memoire *memoire, const Experience *experience){
    if(memoire->nb_experiences_stockees < memoire->capacite_max){//si on a pas encore atteint la capacité max, on incrémente le nombre d'expériences stockées
        memoire->nb_experiences_stockees++;
    }
    memoire->tab_experiences[memoire->indice_prochaine_experience] = *experience;//alors je stocke l'expérience à l'indice de la prochaine expérience
    memoire->indice_prochaine_experience = (memoire->indice_prochaine_experience + 1) % memoire->capacite_max;//je reviens au début si je dépasse la capacité max
    //si on a atteint la capacité max, on écrase les expériences les plus anciennes
}

//Intéressant de sélectionner aléatoirement des expériences dans la mémoire plutôt que de toujours prendre les dernières expériences enregistrées
/*car : En échantillonnant aléatoirement, tu :
1. Réduis la corrélation entre les expériences successives.
2. Permets au réseau de réapprendre à partir de situations variées.
3. Améliore la stabilité de l'apprentissage.
C'est l'un des intérêts majeurs de l'Experience Replay dans le DQN.
*/
void echantillonner_experiences(const Memoire *memoire, Experience *experiences, int nb_experiences){
    if (memoire->nb_experiences_stockees > 0) {
        for(int i = 0; i < nb_experiences; i++){
            int indice = rand() % memoire->nb_experiences_stockees;
            experiences[i] = memoire->tab_experiences[indice];
        }
    }
}

void liberer_memoire(Memoire *memoire){
    free(memoire->tab_experiences);
    memoire->tab_experiences = NULL;
}