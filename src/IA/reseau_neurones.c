//implémentation du réseau de neurones, indépendant du jeu, de l'environnement et de l'IA et des récompenses
#include <stdlib.h>
#include <math.h>
#define LR 0.002f   /* valeur initiale ; entrainement.c la fait ensuite décroître */

#include "reseau_neurones.h"
#include <stdio.h>
#include <string.h>

//Avec un biais, le neurone peut avoir un potentiel non nul, même lorsque toutes ses entrées valent zéro. Il gagne donc en flexibilité pour apprendre.

//Calcul des activations cachees et activations de sorties
void propagation_avant (ReseauNeurones *reseau, const float X_normalises[NB_ENTREES]){

    //Calcul de potentiel pour les neurones caches (connectés aux neurones d'entres)
    for (int i = 0; i < NB_CACHES_PREMIER; i++){
        float potentiel = 0.0f;

        for (int j = 0; j < NB_ENTREES; j++){
            potentiel += reseau->W1[i][j] * X_normalises[j];
        }
        potentiel += reseau->b1[i]; //ajout du biais pour chaque neurone cache de la premiere couche
        //reLu pour transformer mon potentiel en valeur entre 0 et 1 que je stocke dans X_caches_premier
        reseau->X_caches_premier[i] = reLu(potentiel);
    }

    //Calcul de potentiel pour les neurones caches (premiere couche connectés aux neurones caches de la deuxieme couche)
    for (int i = 0; i < NB_CACHES_SECOND; i++){
        float potentiel = 0.0f;

        for (int j = 0; j < NB_CACHES_PREMIER; j++){
            potentiel += reseau->W2[i][j] * reseau->X_caches_premier[j];
        }
        potentiel += reseau->b2[i]; //ajout du biais pour chaque neurone cache de la deuxieme couche
        //reLu pour transformer mon potentiel en valeur entre 0 et 1 que je stocke dans X_caches_second
        reseau->X_caches_second[i] = reLu(potentiel);
    }

    //Calcul de potentiel pour les neurones de sortie (connectés aux neurones de sortie)
    for (int i = 0; i < NB_SORTIES; i++){
        float potentiel = 0.0f;

        for (int j = 0; j < NB_CACHES_SECOND; j++){
            potentiel += reseau->W3[i][j] * reseau->X_caches_second[j];
        }
        potentiel += reseau->b3[i]; //ajout du biais pour chaque neurone de sortie
        //ici je ne fais pas de reLu car je veux que mes sorties soient des valeurs réelles, pas forcément positives
        reseau->X_sorties[i] = potentiel;
    }
}

float reLu(float x){
    return fmaxf(0.0f, x);
}

//On met à jour les poids de W1 et W2 et W3
void maj_des_poids (ReseauNeurones *reseau, const float X_normalises[NB_ENTREES]){

    //maj de W3
    for (int i = 0; i < NB_SORTIES; i++){

        for (int j = 0; j < NB_CACHES_SECOND; j++){
            reseau->W3[i][j] += reseau->eps * reseau->stock_deltas_sorties[i] * reseau->X_caches_second[j];
        }
    reseau->b3[i] += reseau->eps * reseau->stock_deltas_sorties[i]; //maj du biais pour chaque neurone de sortie
    }

    //maj de W2
    for (int i = 0; i < NB_CACHES_SECOND; i++){

        for (int j = 0; j < NB_CACHES_PREMIER; j++){
            reseau->W2[i][j] += reseau->eps * reseau->stock_deltas_caches_second[i] * reseau->X_caches_premier[j];
        }
    reseau->b2[i] += reseau->eps * reseau->stock_deltas_caches_second[i]; //maj du biais pour chaque neurone cache de la deuxieme couche
    }

    //maj de W1
    for (int i = 0; i < NB_CACHES_PREMIER; i++){

        for (int j = 0; j < NB_ENTREES; j++){
            reseau->W1[i][j] += reseau->eps * reseau->stock_deltas_caches_premier[i] * X_normalises[j];
        }
    reseau->b1[i] += reseau->eps * reseau->stock_deltas_caches_premier[i]; //maj du biais pour chaque neurone cache de la premiere couche
    }
}

//pour l'initialisation des poids, je les mets aléatoirement entre 0 et 1
//puis je les normalise pour qu'ils soient compris entre -1 et 1
//enfin je les multiplie par sqrt(6.0f / N) pour qu'ils soient compris entre -sqrt(6.0f / N) et sqrt(6.0f / N)
//cela permet d'ajuster l'amplitude des poids en fonction du nombre de neurones de la couche précédente
void initialisation_reseau(ReseauNeurones *reseau){
    reseau->eps = LR;
    //on initalise les poids aléatoirement de W1
    for (int i = 0; i < NB_CACHES_PREMIER; i++)
    {
        for (int j = 0; j < NB_ENTREES; j++)
        {
            reseau->W1[i][j] = ((float)rand() / RAND_MAX * 2 - 1) * sqrt(6.0f / NB_ENTREES);
        }    
        reseau->b1[i] = 0.0f; //initialisation du biais à 0   
        reseau->X_caches_premier[i] = 0.0f; //initialisation de l'activation des neurones caches premier à 0 
        reseau->stock_deltas_caches_premier[i] = 0.0f; //initialisation du delta des neurones caches premier à 0
    }

    //on initalise les poids aléatoirement de W2
    for (int i = 0; i < NB_CACHES_SECOND; i++)
    {
        for (int j = 0; j < NB_CACHES_PREMIER; j++)
        {
            reseau->W2[i][j] = ((float)rand() / RAND_MAX * 2 - 1) * sqrt(6.0f / NB_CACHES_PREMIER);
        }   
        reseau->b2[i] = 0.0f; //initialisation du biais à 0     
        reseau->X_caches_second[i] = 0.0f; //initialisation de l'activation des neurones caches second à 0
        reseau->stock_deltas_caches_second[i] = 0.0f; //initialisation du delta des neurones caches second à 0
    }

    //on initalise les poids aléatoirement de W3
    for (int i = 0; i < NB_SORTIES; i++)
    {
        for (int j = 0; j < NB_CACHES_SECOND; j++)
        {
            reseau->W3[i][j] = ((float)rand() / RAND_MAX * 2 - 1) * sqrt(6.0f / NB_CACHES_SECOND);
        }   
        reseau->b3[i] = 0.0f; //initialisation du biais à 0    
        reseau->X_sorties[i] = 0.0f; //initialisation de l'activation des neurones de sortie à 0
        reseau->stock_deltas_sorties[i] = 0.0f; //initialisation du delta des neurones de sortie à 0
    }
}

//Rétropogagation : les deltas déterminent la direction dans laquelle il faut ajuster les poids pour réduire l'erreur de prédiction --> correction pendant l'apprentissage
//les 3 deltas de sortie 
void delta_sortie (ReseauNeurones *reseau, int indice_action_choisie, float Q_value_cible){

    for (int i = 0; i < NB_SORTIES; i++){
        if (i == indice_action_choisie){
            float d = Q_value_cible - reseau->X_sorties[i]; //erreur de prédiction (erreur TD)
            if (d >  1.0f) d =  1.0f; //on limite l'erreur à [-1, 1] pour éviter l'explosion des poids
            if (d < -1.0f) d = -1.0f;
            reseau->stock_deltas_sorties[i] = d;
        }else{
            reseau->stock_deltas_sorties[i] = 0.0f; //pas d'erreur pour les autres actions, car elles ne sont pas choisies
        }
    }
}

//CORRIGER LES DELTAS SECOND ET PREMIER

//les 64 deltas cachés
void delta_caches_second (ReseauNeurones *reseau){

    for (int i = 0; i < NB_CACHES_SECOND; i++){

        float somme_neurones = 0.0f;

        for (int j = 0; j < NB_SORTIES; j++){
            somme_neurones += reseau->W3[j][i] * reseau->stock_deltas_sorties[j];
        }
        if (reseau->X_caches_second[i] > 0.0f) { //reLu derivative
            reseau->stock_deltas_caches_second[i] = somme_neurones;
        } else {
            reseau->stock_deltas_caches_second[i] = 0.0f;
        }
    }
}

//les 64 deltas cachés
void delta_caches_premier (ReseauNeurones *reseau){

    for (int i = 0; i < NB_CACHES_PREMIER; i++){

        float somme_neurones = 0.0f;

        for (int j = 0; j < NB_CACHES_SECOND; j++){
            somme_neurones += reseau->W2[j][i] * reseau->stock_deltas_caches_second[j];
        }
        if (reseau->X_caches_premier[i] > 0.0f) { //reLu derivative
            reseau->stock_deltas_caches_premier[i] = somme_neurones;
        } else {
            reseau->stock_deltas_caches_premier[i] = 0.0f;
        }
    }
}

void copier_reseau(const ReseauNeurones *reseau_source, ReseauNeurones *reseau_destination){
    // Copier les poids et biais
    for (int i = 0; i < NB_CACHES_PREMIER; i++){
        reseau_destination->b1[i] = reseau_source->b1[i];
        for (int j = 0; j < NB_ENTREES; j++){
            reseau_destination->W1[i][j] = reseau_source->W1[i][j];
        }
    }
    for (int i = 0; i < NB_CACHES_SECOND; i++){
        reseau_destination->b2[i] = reseau_source->b2[i];
        for (int j = 0; j < NB_CACHES_PREMIER; j++){
            reseau_destination->W2[i][j] = reseau_source->W2[i][j];
        }
    }
    for (int i = 0; i < NB_SORTIES; i++){
        reseau_destination->b3[i] = reseau_source->b3[i];
        for (int j = 0; j < NB_CACHES_SECOND; j++){
            reseau_destination->W3[i][j] = reseau_source->W3[i][j];
        }
    }
}

static const char MARQUEUR[8] = {'D','Q','N','B','R','K','0','1'};

int sauvegarder_reseau(const ReseauNeurones *reseau, const char *chemin){
    FILE *f = fopen(chemin, "wb");
    if (f == NULL) return 0;
    int tailles[4] = { NB_ENTREES, NB_CACHES_PREMIER, NB_CACHES_SECOND, NB_SORTIES };
    int ok = 1;
    ok &= fwrite(MARQUEUR, 1, sizeof(MARQUEUR), f) == sizeof(MARQUEUR);
    ok &= fwrite(tailles, sizeof(int), 4, f) == 4;
    ok &= fwrite(reseau->W1, sizeof(reseau->W1), 1, f) == 1;
    ok &= fwrite(reseau->b1, sizeof(reseau->b1), 1, f) == 1;
    ok &= fwrite(reseau->W2, sizeof(reseau->W2), 1, f) == 1;
    ok &= fwrite(reseau->b2, sizeof(reseau->b2), 1, f) == 1;
    ok &= fwrite(reseau->W3, sizeof(reseau->W3), 1, f) == 1;
    ok &= fwrite(reseau->b3, sizeof(reseau->b3), 1, f) == 1;
    ok &= (fclose(f) == 0);
    return ok;
}

int charger_reseau(ReseauNeurones *reseau, const char *chemin){
    FILE *f = fopen(chemin, "rb");
    if (f == NULL) return 0;
    char marqueur[8];
    int tailles[4];
    int attendu[4] = { NB_ENTREES, NB_CACHES_PREMIER, NB_CACHES_SECOND, NB_SORTIES };
    int ok = 1;
    ok &= fread(marqueur, 1, sizeof(marqueur), f) == sizeof(marqueur);
    ok &= ok && memcmp(marqueur, MARQUEUR, sizeof(MARQUEUR)) == 0;
    ok &= ok && fread(tailles, sizeof(int), 4, f) == 4;
    ok &= ok && memcmp(tailles, attendu, sizeof(attendu)) == 0;
    ok &= ok && fread(reseau->W1, sizeof(reseau->W1), 1, f) == 1;
    ok &= ok && fread(reseau->b1, sizeof(reseau->b1), 1, f) == 1;
    ok &= ok && fread(reseau->W2, sizeof(reseau->W2), 1, f) == 1;
    ok &= ok && fread(reseau->b2, sizeof(reseau->b2), 1, f) == 1;
    ok &= ok && fread(reseau->W3, sizeof(reseau->W3), 1, f) == 1;
    ok &= ok && fread(reseau->b3, sizeof(reseau->b3), 1, f) == 1;
    fclose(f);
    return ok;
}
