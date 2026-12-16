/* Tests unitaires du moteur de simulation.
   Ce programme a son propre main : on le compile a part, sans le module affichage
   gcc tests.c simulation.c robots.c -o tests
   Il n'a besoin ni de la console ni du clavier, ce qui montre que le moteur
   est bien separe de l'IHM. */
#include <stdio.h>
#include <stdlib.h>
#include "simulation.h"
#include "robots.h"

static int nb_echecs = 0;

static void verifier(int condition, const char *nom)
{
    printf("[%s] %s\n", condition ? " OK  " : "ECHEC", nom);
    if (!condition)
        nb_echecs++;
}

/* Pose un dechet sur une case libre */
static void poser_dechet(t_simulation *sim, int lig, int col, int detecte)
{
    sim->grille[lig][col].type = DECHET;
    sim->grille[lig][col].detecte = detecte;
    sim->grille[lig][col].categorie = VERRE;
    sim->grille[lig][col].reserve = -1;
    sim->nb_presents++;
}

/* Eloigne les robots dans le coin bas droit pour qu'ils ne genent pas un test */
static void ranger_robots(t_simulation *sim)
{
    int i;
    for (i = 0; i < NB_ROBOTS; i++) {
        sim->robots[i].pos.lig = NB_LIGNES - 1;
        sim->robots[i].pos.col = NB_COLONNES - 1 - i;
    }
}

void test_grille(void)
{
    t_simulation sim;
    int lig, col, toutes_reliees = 1;

    initialiser_simulation(&sim, 0, MODE_MANUEL);
    verifier(case_dans_grille(0, 0) && case_dans_grille(NB_LIGNES - 1, NB_COLONNES - 1),
             "case_dans_grille : coins de la grille acceptes");
    verifier(!case_dans_grille(-1, 5) && !case_dans_grille(5, NB_COLONNES),
             "case_dans_grille : cases hors grille refusees");
    verifier(sim.grille[sim.centre.lig][sim.centre.col].type == CENTRE,
             "carte fixe : centre de collecte trouve");

    for (lig = 0; lig < NB_LIGNES; lig++)
        for (col = 0; col < NB_COLONNES; col++)
            if (sim.grille[lig][col].type != OBSTACLE && sim.carte_centre[lig][col] == DIST_INCONNUE)
                toutes_reliees = 0;
    verifier(toutes_reliees, "carte fixe : toutes les cases libres sont reliees au centre");
}

void test_drone(void)
{
    t_simulation sim;

    initialiser_simulation(&sim, 0, MODE_MANUEL);
    sim.drone.lig = 0;
    sim.drone.col = 0;
    deplacer_drone(&sim, -1, 0);
    verifier(sim.drone.lig == 0 && sim.drone.col == 0, "drone : ne sort pas de la grille");

    sim.drone.lig = 1;              // case (1,2) = obstacle
    sim.drone.col = 1;
    deplacer_drone(&sim, 0, 1);
    verifier(sim.drone.col == 1, "drone : bloque par un obstacle");

    deplacer_drone(&sim, 1, 0);
    verifier(sim.drone.lig == 2 && sim.drone.col == 1, "drone : deplacement normal");
}

void test_detection(void)
{
    t_simulation sim;

    initialiser_simulation(&sim, 0, MODE_MANUEL);
    ranger_robots(&sim);
    sim.drone.lig = 7;
    sim.drone.col = 20;
    poser_dechet(&sim, 8, 21, 0);   // case voisine (diagonale)
    poser_dechet(&sim, 7, 22, 0);   // a 2 cases
    detecter_dechets(&sim);
    verifier(sim.grille[8][21].detecte == 1, "detection : dechet sur une case voisine detecte");
    verifier(sim.grille[7][22].detecte == 0, "detection : dechet a 2 cases non detecte");
    verifier(sim.nb_detectes[VERRE] == 1, "detection : compteur de detectes mis a jour");
}

void test_collecte_manuelle(void)
{
    t_simulation sim;

    initialiser_simulation(&sim, 0, MODE_MANUEL);
    ranger_robots(&sim);
    sim.robots[0].pos.lig = sim.centre.lig - 1;
    sim.robots[0].pos.col = sim.centre.col - 3;

    poser_dechet(&sim, sim.centre.lig - 1, sim.centre.col - 2, 0);
    deplacer_robot(&sim, 0, 0, 1);
    verifier(sim.robots[0].charge == 0, "collecte : un dechet non detecte n'est pas ramasse");

    sim.robots[0].pos.col = sim.centre.col - 3;
    sim.grille[sim.centre.lig - 1][sim.centre.col - 2].detecte = 1;
    deplacer_robot(&sim, 0, 0, 1);
    verifier(sim.robots[0].charge == 1 && sim.nb_presents == 0, "collecte : dechet detecte ramasse");

    sim.robots[0].pos.lig = sim.centre.lig;
    sim.robots[0].pos.col = sim.centre.col - 1;
    deplacer_robot(&sim, 0, 0, 1);
    verifier(sim.robots[0].charge == 0 && sim.nb_collectes[VERRE] == 1 && sim.robots[0].nb_collectes == 1,
             "depot : dechet depose au centre et compte");
}

void test_deux_robots(void)
{
    t_simulation sim;
    int bouge;

    initialiser_simulation(&sim, 0, MODE_MANUEL);
    sim.robots[0].pos.lig = 7;
    sim.robots[0].pos.col = 20;
    sim.robots[1].pos.lig = 7;
    sim.robots[1].pos.col = 21;
    bouge = deplacer_robot(&sim, 0, 0, 1);
    verifier(!bouge && sim.robots[0].pos.col == 20, "robots : deux robots ne vont pas sur la meme case");
}

void test_distances(void)
{
    t_simulation sim;

    initialiser_simulation(&sim, 0, MODE_MANUEL);
    verifier(sim.carte_centre[sim.centre.lig][sim.centre.col] == 0, "distances : 0 sur le centre");
    verifier(sim.carte_centre[sim.centre.lig][sim.centre.col + 1] == 1, "distances : 1 sur une case voisine");
    verifier(sim.carte_centre[1][2] == DIST_INCONNUE, "distances : inconnue sur un obstacle");
    // contournement : depuis (0,0) jusqu'au centre en (10,19), il faut au moins 10+19 pas
    verifier(sim.carte_centre[0][0] >= 29, "distances : plus court chemin coherent");
}

void test_attribution(void)
{
    t_simulation sim;

    initialiser_simulation(&sim, 0, MODE_AUTO);
    poser_dechet(&sim, 7, 15, 1);
    poser_dechet(&sim, 7, 25, 1);
    piloter_robots_auto(&sim);
    verifier(sim.grille[7][15].reserve != -1 && sim.grille[7][25].reserve != -1
             && sim.grille[7][15].reserve != sim.grille[7][25].reserve,
             "mode auto : deux dechets attribues a deux robots differents");
    verifier(sim.robots[0].etat == ETAT_VERS_DECHET || sim.robots[1].etat == ETAT_VERS_DECHET,
             "mode auto : un robot passe dans l'etat VERS_DECHET");
}

void test_mode_auto_complet(void)
{
    t_simulation sim;
    int t = 0;

    initialiser_simulation(&sim, 0, MODE_AUTO);
    poser_dechet(&sim, 0, 0, 1);
    poser_dechet(&sim, 19, 39, 1);
    poser_dechet(&sim, 0, 39, 1);
    poser_dechet(&sim, 19, 0, 1);
    poser_dechet(&sim, 11, 30, 1);
    while (total_collectes(&sim) < 5 && t < 2000) {
        piloter_robots_auto(&sim);
        t++;
    }
    verifier(total_collectes(&sim) == 5, "mode auto : 5 dechets collectes sans intervention");
    printf("        (%d pas de robots)\n", t);
}

void test_changement_mode(void)
{
    t_simulation sim;

    initialiser_simulation(&sim, 0, MODE_AUTO);
    poser_dechet(&sim, 7, 15, 1);
    piloter_robots_auto(&sim);
    changer_mode(&sim);
    verifier(sim.mode == MODE_MANUEL && sim.grille[7][15].reserve == -1,
             "changement de mode : auto -> manuel annule les attributions");

    sim.robots[2].charge = 1;
    changer_mode(&sim);
    verifier(sim.mode == MODE_AUTO && sim.robots[2].etat == ETAT_VERS_CENTRE,
             "changement de mode : manuel -> auto, un robot charge rentre au centre");
}

void test_apparition(void)
{
    t_simulation sim;
    int t, lig, col, ok = 1;

    initialiser_simulation(&sim, 0, MODE_MANUEL);
    for (t = 0; t < 20000; t++)
        faire_apparaitre_dechet(&sim);
    for (lig = 0; lig < NB_LIGNES; lig++)
        for (col = 0; col < NB_COLONNES; col++)
            if (sim.grille[lig][col].type == DECHET && robot_sur_case(&sim, lig, col) != -1)
                ok = 0;
    verifier(sim.nb_presents == MAX_DECHETS, "apparition : le nombre de dechets plafonne a MAX_DECHETS");
    verifier(ok, "apparition : jamais de dechet sous un robot");
}

void test_carte_aleatoire(void)
{
    t_simulation sim;
    int n, lig, col, i, j, ok = 1;

    for (n = 0; n < 200; n++) {
        initialiser_simulation(&sim, 1, MODE_AUTO);
        for (lig = 0; lig < NB_LIGNES; lig++)
            for (col = 0; col < NB_COLONNES; col++)
                if (sim.grille[lig][col].type != OBSTACLE && sim.carte_centre[lig][col] == DIST_INCONNUE)
                    ok = 0;
        for (i = 0; i < NB_ROBOTS; i++) {
            if (sim.grille[sim.robots[i].pos.lig][sim.robots[i].pos.col].type != LIBRE)
                ok = 0;
            for (j = i + 1; j < NB_ROBOTS; j++)
                if (sim.robots[i].pos.lig == sim.robots[j].pos.lig && sim.robots[i].pos.col == sim.robots[j].pos.col)
                    ok = 0;
        }
    }
    verifier(ok, "carte aleatoire (200 essais) : reliee au centre, robots bien places");
}

int main()
{
    srand(42);   // graine fixe : les tests donnent toujours le meme resultat
    printf("===== Tests du moteur EcoBots =====\n\n");
    test_grille();
    test_drone();
    test_detection();
    test_collecte_manuelle();
    test_deux_robots();
    test_distances();
    test_attribution();
    test_mode_auto_complet();
    test_changement_mode();
    test_apparition();
    test_carte_aleatoire();
    printf("\n%d echec(s)\n", nb_echecs);
    return nb_echecs;
}
