/* EcoBots - Projet Informatique 1, ING1 ECE 2026-2027, groupe 05
   Elyne BOMMERT, Adam OBERT, Nuno OLIVEIRA */
#include <stdlib.h>
#include <time.h>
#include "simulation.h"
#include "affichage.h"

#define MAX_COMMANDES_PAR_TOUR 5

int main()
{
    t_simulation sim;
    t_commande cmd;
    int mode, carte_aleatoire, n;

    srand(time(NULL));
    menu_demarrage(&mode, &carte_aleatoire);
    initialiser_simulation(&sim, carte_aleatoire, mode);
    preparer_ecran();
    afficher_reserve(&sim);

    // boucle evenementielle : le programme tourne meme sans action de l'utilisateur
    while (!sim.fin) {
        n = 0;
        do {
            cmd = lire_commande();
            appliquer_commande(&sim, cmd);
            n++;
        } while (cmd != AUCUNE && n < MAX_COMMANDES_PAR_TOUR && !sim.fin);

        if (!sim.fin) {
            mettre_a_jour(&sim);
            afficher_reserve(&sim);
            attendre(PAUSE_MS);
        }
    }

    afficher_statistiques(&sim);
    return 0;
}
