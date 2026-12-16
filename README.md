# EcoBots

Projet Informatique 1 : ECE ING1, groupe 05 : Elyne BOMMERT, Adam OBERT, Nuno OLIVEIRA.

Simulation en C de la surveillance d'une réserve naturelle : un drone repère les déchets, des robots les ramassent et les rapportent au centre de collecte, en mode manuel ou automatique.

## Fichiers

- `main.c` : boucle principale
- `simulation.c/.h` : moteur de la simulation (grille, drone, déchets)
- `robots.c/.h` : déplacements et mode automatique des robots
- `affichage.c/.h` : affichage de la réserve et du panneau d'informations
- `affichage_console.c/.h` : fonctions console fournies par le cours
- `tests.c` : tests unitaires (programme séparé, avec son propre `main`)

## Compiler

Ouvrir `Code_final.cbp` dans Code::Blocks puis Build and run, ou en ligne de commande :

```
gcc main.c simulation.c robots.c affichage.c affichage_console.c -o ecobots
gcc tests.c simulation.c robots.c -o tests
```
# Commandes :
  Z Q S D     deplacer le drone
  I J K L     deplacer le robot selectionne (mode manuel)
  1 2 3       choisir le robot pilote
  M           passer du mode manuel au mode automatique (et inversement)
  Echap       quitter et afficher les statistiques

Ecran : D drone, 1 2 3 robots (fond rouge = robot pilote, fond vert = robot charge),
maison = centre, arbre = obstacle, helicoptere = drone, robot = robot (fond rouge : pilote, vert : charge), brique de jus/bocal/boulon = dechet plastique/verre/metal.
