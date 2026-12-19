#ifndef EVALUATION_H
#define EVALUATION_H

/* Joue nb_parties parties SANS fenêtre ni apprentissage avec le réseau enregistré dans 'chemin',
 * puis affiche les résultats. nb_briques : nombre de briques au départ (50 = jeu normal ; 1 = une seule brique,
 * dont la position change à chaque partie pour couvrir les 50 emplacements). timeout : limite de ticks par partie.
 * Si taux_victoire n'est pas NULL, y écrit le taux de victoire (en %). Renvoie 0 si tout s'est bien passé, 1 sinon. */
int evaluer_fichier(const char *chemin, int nb_parties, int nb_briques, int timeout, double *taux_victoire);

/* Enchaîne tous les tests du rapport avec le réseau 'chemin' et affiche un récapitulatif :
 *   1) 1000 parties normales (50 briques)   2) 1000 parties avec une seule brique.
 * Limite de TICKS_LIMITE_TESTS ticks par partie. Renvoie 0 si tout s'est bien passé. */
int evaluer_tout(const char *chemin);

#endif
