#ifndef AFFICHAGE_H_INCLUDED
#define AFFICHAGE_H_INCLUDED
#include "simulation.h"

/* Module IHM : tous les affichages et toutes les saisies clavier.
   Le moteur (simulation, robots) ne fait jamais de printf ni de getch. */

#define X_GRILLE 2        // position de la grille a l'ecran
#define Y_GRILLE 2
#define LARGEUR_CASE 2    // une case = 2 colonnes de console (un emoji prend 2 colonnes)
#define X_PANNEAU (X_GRILLE + LARGEUR_CASE * NB_COLONNES + 3)

#define AVEC_EMOJIS 1     // mettre 0 si la console n'affiche pas les emojis

void menu_demarrage(int *mode, int *carte_aleatoire);
void preparer_ecran(void);
t_commande lire_commande(void);
void afficher_reserve(const t_simulation *sim);
void afficher_panneau(const t_simulation *sim);
void afficher_statistiques(const t_simulation *sim);
void attendre(int ms);

#endif // AFFICHAGE_H_INCLUDED
