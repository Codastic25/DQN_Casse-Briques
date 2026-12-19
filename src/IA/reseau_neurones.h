#ifndef RESEAU_NEURONES_H
#define RESEAU_NEURONES_H

#define NB_ENTREES 8 
#define NB_CACHES_PREMIER 64 
#define NB_CACHES_SECOND 64 
#define NB_SORTIES 3 

typedef struct {
    float W1[NB_CACHES_PREMIER][NB_ENTREES];
    float W2[NB_CACHES_SECOND][NB_CACHES_PREMIER];
    float W3[NB_SORTIES][NB_CACHES_SECOND]; 
    float b1[NB_CACHES_PREMIER];
    float b2[NB_CACHES_SECOND];
    float b3[NB_SORTIES];
    float X_caches_premier[NB_CACHES_PREMIER]; //activation neurones caches premier
    float X_caches_second[NB_CACHES_SECOND]; //activation neurones caches second
    float X_sorties[NB_SORTIES]; //activation neurones de sortie
    float stock_deltas_sorties[NB_SORTIES];//tableau qui conserve les 3 deltas sortie
    float stock_deltas_caches_premier[NB_CACHES_PREMIER];//tableau qui conserve les 64 deltas caches de la premiere couche
    float stock_deltas_caches_second[NB_CACHES_SECOND];//tableau qui conserve les 64 deltas caches de la deuxieme couche
    float eps;
} ReseauNeurones;

void propagation_avant (ReseauNeurones *reseau, const float X_normalises[NB_ENTREES]);
float reLu(float x);

void initialisation_reseau(ReseauNeurones *reseau);
void maj_des_poids (ReseauNeurones *reseau, const float X_normalises[NB_ENTREES]);

void delta_caches_premier (ReseauNeurones *reseau);
void delta_caches_second (ReseauNeurones *reseau);
void delta_sortie (ReseauNeurones *reseau, int indice_action_choisie, float Q_value_cible);

void copier_reseau(const ReseauNeurones *reseau_source, ReseauNeurones *reseau_destination);
int sauvegarder_reseau(const ReseauNeurones *reseau, const char *chemin);
int charger_reseau(ReseauNeurones *reseau, const char *chemin);

#endif