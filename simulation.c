#include <stdlib.h>
#include "simulation.h"
#include "robots.h"

/* Carte de base : # obstacle, C centre de collecte, . zone libre */
static const char *CARTE[NB_LIGNES] = {
    "........................................",
    "..####.........................######...",
    "..######...........####.........####....",
    "...####...........#######...............",
    "..................########......##......",
    "........###........######......####.....",
    ".......#####.........##...........##....",
    "........###.............................",
    "....................................##..",
    "..##...........................#######..",
    "..###..............C...........######...",
    "..###...................................",
    "...........#####........................",
    "..........######.......###..............",
    "...........###.........#####.......###..",
    ".......................####.......#####.",
    "...####............................###..",
    "..######.........######.................",
    "...####...........####..................",
    "........................................"
};

/* Remplit la grille a partir de la carte de base */
void charger_carte_fixe(t_simulation *sim)
{
    int lig, col;
    for (lig = 0; lig < NB_LIGNES; lig++) {
        for (col = 0; col < NB_COLONNES; col++) {
            if (CARTE[lig][col] == '#')
                sim->grille[lig][col].type = OBSTACLE;
            else if (CARTE[lig][col] == 'C') {
                sim->grille[lig][col].type = CENTRE;
                sim->centre.lig = lig;
                sim->centre.col = col;
            }
            else
                sim->grille[lig][col].type = LIBRE;
        }
    }
}

/* Extension 1 : reserve generee aleatoirement.
   On pose des zones rectangulaires d'obstacles puis le centre sur une case libre. */
void generer_carte_aleatoire(t_simulation *sim)
{
    int lig, col, z, haut, larg, l0, c0;

    for (lig = 0; lig < NB_LIGNES; lig++)
        for (col = 0; col < NB_COLONNES; col++)
            sim->grille[lig][col].type = LIBRE;

    for (z = 0; z < NB_ZONES_OBSTACLES; z++) {
        haut = 2 + rand() % 3;          // entre 2 et 4 lignes
        larg = 3 + rand() % 6;          // entre 3 et 8 colonnes
        l0 = rand() % (NB_LIGNES - haut);
        c0 = rand() % (NB_COLONNES - larg);
        for (lig = l0; lig < l0 + haut; lig++)
            for (col = c0; col < c0 + larg; col++)
                sim->grille[lig][col].type = OBSTACLE;
    }

    do {
        sim->centre.lig = 2 + rand() % (NB_LIGNES - 4);
        sim->centre.col = 2 + rand() % (NB_COLONNES - 4);
    } while (sim->grille[sim->centre.lig][sim->centre.col].type != LIBRE);
    sim->grille[sim->centre.lig][sim->centre.col].type = CENTRE;
}

void initialiser_simulation(t_simulation *sim, int carte_aleatoire, int mode)
{
    int lig, col, i;

    if (carte_aleatoire)
        generer_carte_aleatoire(sim);
    else
        charger_carte_fixe(sim);

    for (lig = 0; lig < NB_LIGNES; lig++) {
        for (col = 0; col < NB_COLONNES; col++) {
            sim->grille[lig][col].detecte = 0;
            sim->grille[lig][col].categorie = PLASTIQUE;
            sim->grille[lig][col].reserve = -1;
        }
    }

    // distances au centre : servent au retour des robots en mode auto
    calculer_distances(sim, sim->centre, sim->carte_centre);

    // les zones coupees du centre deviennent des obstacles (sinon un dechet
    // pourrait apparaitre a un endroit qu'aucun robot ne peut atteindre)
    for (lig = 0; lig < NB_LIGNES; lig++)
        for (col = 0; col < NB_COLONNES; col++)
            if (sim->carte_centre[lig][col] == DIST_INCONNUE)
                sim->grille[lig][col].type = OBSTACLE;

    sim->drone = sim->centre;
    placer_robots(sim);
    sim->robot_actif = 0;
    sim->mode = mode;

    sim->nb_presents = 0;
    for (i = 0; i < NB_CATEGORIES; i++) {
        sim->nb_apparus[i] = 0;
        sim->nb_detectes[i] = 0;
        sim->nb_collectes[i] = 0;
    }
    sim->tour = 0;
    sim->fin = 0;
}

int case_dans_grille(int lig, int col)
{
    return lig >= 0 && lig < NB_LIGNES && col >= 0 && col < NB_COLONNES;
}

/* Une case est accessible si elle est dans la grille et n'est pas un obstacle */
int case_accessible(const t_simulation *sim, int lig, int col)
{
    return case_dans_grille(lig, col) && sim->grille[lig][col].type != OBSTACLE;
}

/* Retourne le numero du robot present sur la case, -1 si aucun */
int robot_sur_case(const t_simulation *sim, int lig, int col)
{
    int i;
    for (i = 0; i < NB_ROBOTS; i++)
        if (sim->robots[i].pos.lig == lig && sim->robots[i].pos.col == col)
            return i;
    return -1;
}

/* Traduit une commande en action sur la simulation */
void appliquer_commande(t_simulation *sim, t_commande cmd)
{
    switch (cmd) {
        case DRONE_HAUT:   deplacer_drone(sim, -1, 0); break;
        case DRONE_BAS:    deplacer_drone(sim, 1, 0);  break;
        case DRONE_GAUCHE: deplacer_drone(sim, 0, -1); break;
        case DRONE_DROITE: deplacer_drone(sim, 0, 1);  break;

        // en mode auto les robots ne sont pas pilotables au clavier
        case ROBOT_HAUT:
            if (sim->mode == MODE_MANUEL) deplacer_robot(sim, sim->robot_actif, -1, 0);
            break;
        case ROBOT_BAS:
            if (sim->mode == MODE_MANUEL) deplacer_robot(sim, sim->robot_actif, 1, 0);
            break;
        case ROBOT_GAUCHE:
            if (sim->mode == MODE_MANUEL) deplacer_robot(sim, sim->robot_actif, 0, -1);
            break;
        case ROBOT_DROITE:
            if (sim->mode == MODE_MANUEL) deplacer_robot(sim, sim->robot_actif, 0, 1);
            break;

        case CHOIX_ROBOT_1: choisir_robot_actif(sim, 0); break;
        case CHOIX_ROBOT_2: choisir_robot_actif(sim, 1); break;
        case CHOIX_ROBOT_3: choisir_robot_actif(sim, 2); break;
        case CHANGER_MODE:  changer_mode(sim); break;
        case QUITTER:       sim->fin = 1; break;
        default: break;
    }
}

void deplacer_drone(t_simulation *sim, int dlig, int dcol)
{
    int nl = sim->drone.lig + dlig;
    int nc = sim->drone.col + dcol;

    // le drone vole : seuls les obstacles et les bords le bloquent
    if (case_accessible(sim, nl, nc)) {
        sim->drone.lig = nl;
        sim->drone.col = nc;
    }
}

/* Les dechets sur la case du drone et les 8 cases voisines deviennent detectes */
void detecter_dechets(t_simulation *sim)
{
    int dl, dc, l, c;
    t_case *pc;

    for (dl = -1; dl <= 1; dl++) {
        for (dc = -1; dc <= 1; dc++) {
            l = sim->drone.lig + dl;
            c = sim->drone.col + dc;
            if (case_dans_grille(l, c)) {
                pc = &sim->grille[l][c];
                if (pc->type == DECHET && !pc->detecte) {
                    pc->detecte = 1;
                    sim->nb_detectes[pc->categorie]++;
                }
            }
        }
    }
}

/* Collecte et depot pour le robot num, appele apres chacun de ses deplacements */
void gerer_robot(t_simulation *sim, int num)
{
    t_robot *r = &sim->robots[num];
    t_case *pc = &sim->grille[r->pos.lig][r->pos.col];

    if (!r->charge && pc->type == DECHET && pc->detecte) {
        // en mode auto, un robot ne prend que le dechet qui lui a ete attribue
        if (sim->mode == MODE_MANUEL || pc->reserve == num) {
            r->charge = 1;
            r->categorie_chargee = pc->categorie;
            pc->type = LIBRE;
            pc->detecte = 0;
            pc->reserve = -1;
            sim->nb_presents--;
        }
    }
    else if (r->charge && pc->type == CENTRE) {
        r->charge = 0;
        r->nb_collectes++;
        sim->nb_collectes[r->categorie_chargee]++;
    }
}

void faire_apparaitre_dechet(t_simulation *sim)
{
    int essais = 0, lig, col, trouve = 0;

    if (sim->nb_presents >= MAX_DECHETS || rand() % 100 >= PROBA_APPARITION)
        return;

    while (!trouve && essais < MAX_ESSAIS) {
        lig = rand() % NB_LIGNES;
        col = rand() % NB_COLONNES;
        essais++;
        if (sim->grille[lig][col].type == LIBRE
            && robot_sur_case(sim, lig, col) == -1
            && !(lig == sim->drone.lig && col == sim->drone.col))
            trouve = 1;
    }

    if (trouve) {
        sim->grille[lig][col].type = DECHET;
        sim->grille[lig][col].detecte = 0;
        sim->grille[lig][col].reserve = -1;
        sim->grille[lig][col].categorie = rand() % NB_CATEGORIES; // extension 2
        sim->nb_apparus[sim->grille[lig][col].categorie]++;
        sim->nb_presents++;
    }
}

int total_collectes(const t_simulation *sim)
{
    int i, total = 0;
    for (i = 0; i < NB_CATEGORIES; i++)
        total += sim->nb_collectes[i];
    return total;
}

/* Dechets detectes mais encore dans la reserve */
int total_detectes_en_attente(const t_simulation *sim)
{
    int lig, col, n = 0;
    for (lig = 0; lig < NB_LIGNES; lig++)
        for (col = 0; col < NB_COLONNES; col++)
            if (sim->grille[lig][col].type == DECHET && sim->grille[lig][col].detecte)
                n++;
    return n;
}

/* Mise a jour faite a chaque tour, apres les commandes de l'utilisateur */
void mettre_a_jour(t_simulation *sim)
{
    detecter_dechets(sim);
    if (sim->mode == MODE_AUTO && sim->tour % PERIODE_AUTO == 0)
        piloter_robots_auto(sim);
    faire_apparaitre_dechet(sim);
    sim->tour++;
}
