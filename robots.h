#ifndef ROBOTS_H_INCLUDED
#define ROBOTS_H_INCLUDED
#include "simulation.h"

/* Module ajoute apres le mail du client :
   gestion de plusieurs robots et du mode automatique */

#define DIST_INCONNUE -1

void placer_robots(t_simulation *sim);
int deplacer_robot(t_simulation *sim, int num, int dlig, int dcol);
void choisir_robot_actif(t_simulation *sim, int num);
void changer_mode(t_simulation *sim);
void calculer_distances(const t_simulation *sim, t_position depart, int dist[NB_LIGNES][NB_COLONNES]);
int choisir_cible(t_simulation *sim, int num);
int avancer_vers(t_simulation *sim, int num, int dist[NB_LIGNES][NB_COLONNES]);
void quitter_centre(t_simulation *sim, int num);
void piloter_robot_auto(t_simulation *sim, int num);
void piloter_robots_auto(t_simulation *sim);

#endif // ROBOTS_H_INCLUDED
