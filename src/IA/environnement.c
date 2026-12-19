//interface environnement entre le jeu et l'intelligence artificielle
//transformer les informations du jeu en informations exploitables par le réseau de neurones

#include "environnement.h"

//récupère l'état actuel du jeu et le transmet au réseau de neurones.
void get_state(const Game *g, float etat[STATE_SIZE]){
    game_get_state(g, etat);
}


//convertit l'indice de sortie du réseau en Action, puis appelle game_step. 
//Elle récupère ainsi directement la récompense et l'information done
StepResult appliquer_action(Game *g, int action){
    
    Action a;
    switch(action){
        case 0:
            a = ACTION_LEFT;
            break;
        case 1:
            a = ACTION_STAY;
            break;
        case 2:
            a = ACTION_RIGHT;
            break;
        default:
            a = ACTION_STAY; //par défaut, on ne bouge pas
            break;
    }
    return game_step(g, a);
} 
