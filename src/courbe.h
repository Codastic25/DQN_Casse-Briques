// courbe.h : trace la courbe d'apprentissage dans un fichier PNG (fond blanc), sans bibliotheque externe
// en dehors de SDL2 / SDL2_image (deja utilisees par le projet).
#ifndef COURBE_H
#define COURBE_H

// Memorise un point d'evaluation (a appeler apres chaque evaluation periodique).
void courbe_ajouter(int episode, float score_moyen, float taux_victoire);

// Dessine la courbe et l'enregistre dans 'fichier' (PNG). Renvoie 1 si OK, 0 sinon.
//   nb_episodes     : nombre total d'episodes (largeur de l'axe horizontal)
//   episode_meilleur: episode du meilleur reseau (repere dore), 0 pour ne pas en afficher
//   parties_eval    : nombre de parties par evaluation (sert aux barres d'erreur a 95 %)
int courbe_tracer(const char *fichier, int nb_episodes, int episode_meilleur, int parties_eval);

#endif
