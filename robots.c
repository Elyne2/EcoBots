#include <stdlib.h>
#include "robots.h"

/* Place les robots sur les cases libres les plus proches du centre */
void placer_robots(t_simulation *sim)
{
    int place = 0, d = 1, lig, col, i;

    while (place < NB_ROBOTS && d < NB_LIGNES * NB_COLONNES) {
        for (lig = 0; lig < NB_LIGNES && place < NB_ROBOTS; lig++) {
            for (col = 0; col < NB_COLONNES && place < NB_ROBOTS; col++) {
                if (sim->carte_centre[lig][col] == d && sim->grille[lig][col].type == LIBRE) {
                    sim->robots[place].pos.lig = lig;
                    sim->robots[place].pos.col = col;
                    place++;
                }
            }
        }
        d++;
    }

    for (i = 0; i < NB_ROBOTS; i++) {
        sim->robots[i].charge = 0;
        sim->robots[i].categorie_chargee = PLASTIQUE;
        sim->robots[i].etat = ETAT_ATTENTE;
        sim->robots[i].cible = sim->centre;
        sim->robots[i].bloque = 0;
        sim->robots[i].nb_collectes = 0;
    }
}

/* Deplace le robot num d'une case. Retourne 1 si le deplacement a eu lieu.
   Deux robots ne peuvent pas etre sur la meme case. */
int deplacer_robot(t_simulation *sim, int num, int dlig, int dcol)
{
    t_robot *r = &sim->robots[num];
    int nl = r->pos.lig + dlig;
    int nc = r->pos.col + dcol;

    if (!case_accessible(sim, nl, nc) || robot_sur_case(sim, nl, nc) != -1)
        return 0;

    r->pos.lig = nl;
    r->pos.col = nc;
    gerer_robot(sim, num);
    return 1;
}

void choisir_robot_actif(t_simulation *sim, int num)
{
    if (num >= 0 && num < NB_ROBOTS)
        sim->robot_actif = num;
}

/* Bascule manuel <-> auto. On remet les automates dans un etat coherent. */
void changer_mode(t_simulation *sim)
{
    int i, lig, col;

    // on annule les attributions en cours dans les deux sens
    for (lig = 0; lig < NB_LIGNES; lig++)
        for (col = 0; col < NB_COLONNES; col++)
            sim->grille[lig][col].reserve = -1;

    if (sim->mode == MODE_MANUEL) {
        sim->mode = MODE_AUTO;
        for (i = 0; i < NB_ROBOTS; i++) {
            sim->robots[i].etat = sim->robots[i].charge ? ETAT_VERS_CENTRE : ETAT_ATTENTE;
            sim->robots[i].bloque = 0;
        }
    }
    else {
        sim->mode = MODE_MANUEL;
        for (i = 0; i < NB_ROBOTS; i++)
            sim->robots[i].etat = ETAT_ATTENTE;
    }
}

/* Calcule dans dist la longueur du plus court chemin entre depart et chaque case.
   Propagation par vagues : les voisins des cases a distance k sont a k+1.
   Les cases inaccessibles gardent DIST_INCONNUE. Les robots ne comptent pas
   comme obstacles (ils bougent). */
void calculer_distances(const t_simulation *sim, t_position depart, int dist[NB_LIGNES][NB_COLONNES])
{
    int lig, col, k = 0, modif = 1, v, nl, nc;
    int dl[4] = {-1, 1, 0, 0};
    int dc[4] = {0, 0, -1, 1};

    for (lig = 0; lig < NB_LIGNES; lig++)
        for (col = 0; col < NB_COLONNES; col++)
            dist[lig][col] = DIST_INCONNUE;

    if (!case_accessible(sim, depart.lig, depart.col))
        return;
    dist[depart.lig][depart.col] = 0;

    while (modif) {
        modif = 0;
        for (lig = 0; lig < NB_LIGNES; lig++) {
            for (col = 0; col < NB_COLONNES; col++) {
                if (dist[lig][col] == k) {
                    for (v = 0; v < 4; v++) {
                        nl = lig + dl[v];
                        nc = col + dc[v];
                        if (case_accessible(sim, nl, nc) && dist[nl][nc] == DIST_INCONNUE) {
                            dist[nl][nc] = k + 1;
                            modif = 1;
                        }
                    }
                }
            }
        }
        k++;
    }
}

/* Cherche le dechet detecte et libre le plus proche du robot (en nombre de pas).
   S'il y en a un, il est reserve pour ce robot. Retourne 1 si une cible a ete trouvee. */
int choisir_cible(t_simulation *sim, int num)
{
    t_robot *r = &sim->robots[num];
    int lig, col, d, meilleure = -1;
    t_position cible;

    // on reutilise carte_cible pour avoir les distances depuis le robot
    calculer_distances(sim, r->pos, r->carte_cible);

    for (lig = 0; lig < NB_LIGNES; lig++) {
        for (col = 0; col < NB_COLONNES; col++) {
            d = r->carte_cible[lig][col];
            if (sim->grille[lig][col].type == DECHET && sim->grille[lig][col].detecte
                && sim->grille[lig][col].reserve == -1 && d != DIST_INCONNUE
                && (meilleure == -1 || d < meilleure)) {
                meilleure = d;
                cible.lig = lig;
                cible.col = col;
            }
        }
    }

    if (meilleure == -1)
        return 0;

    sim->grille[cible.lig][cible.col].reserve = num;
    r->cible = cible;
    calculer_distances(sim, cible, r->carte_cible);  // distances jusqu'a la cible
    return 1;
}

/* Fait avancer le robot d'un pas vers le point ou dist vaut 0.
   Retourne 1 si le robot est deja arrive, 0 sinon. */
int avancer_vers(t_simulation *sim, int num, int dist[NB_LIGNES][NB_COLONNES])
{
    t_robot *r = &sim->robots[num];
    int d = dist[r->pos.lig][r->pos.col];
    int v, nl, nc, a_bouge = 0;
    int dl[4] = {-1, 1, 0, 0};
    int dc[4] = {0, 0, -1, 1};

    if (d == 0)
        return 1;

    // on cherche un voisin plus proche de l'objectif
    for (v = 0; v < 4 && !a_bouge; v++) {
        nl = r->pos.lig + dl[v];
        nc = r->pos.col + dc[v];
        if (case_dans_grille(nl, nc) && dist[nl][nc] == d - 1)
            a_bouge = deplacer_robot(sim, num, dl[v], dc[v]);
    }

    if (a_bouge) {
        r->bloque = 0;
    }
    else {
        // chemin bloque par un autre robot : apres 3 tours on fait un pas de cote
        r->bloque++;
        if (r->bloque >= 3) {
            v = rand() % 4;
            deplacer_robot(sim, num, dl[v], dc[v]);
            r->bloque = 0;
        }
    }
    return 0;
}

/* Un robot sans mission libere le centre pour ne pas gener les autres */
void quitter_centre(t_simulation *sim, int num)
{
    int v;
    int dl[4] = {-1, 1, 0, 0};
    int dc[4] = {0, 0, -1, 1};
    t_robot *r = &sim->robots[num];

    if (r->pos.lig == sim->centre.lig && r->pos.col == sim->centre.col)
        for (v = 0; v < 4; v++)
            if (deplacer_robot(sim, num, dl[v], dc[v]))
                return;
}

/* Automate d'un robot en mode automatique (cf. diagramme d'etats du compte rendu) */
void piloter_robot_auto(t_simulation *sim, int num)
{
    t_robot *r = &sim->robots[num];
    t_case *pc;

    switch (r->etat) {
        case ETAT_ATTENTE:
            if (r->charge)
                r->etat = ETAT_VERS_CENTRE;
            else if (choisir_cible(sim, num))
                r->etat = ETAT_VERS_DECHET;
            else
                quitter_centre(sim, num);
            break;

        case ETAT_VERS_DECHET:
            pc = &sim->grille[r->cible.lig][r->cible.col];
            if (pc->type != DECHET || pc->reserve != num) {
                r->etat = ETAT_ATTENTE;          // le dechet n'est plus la
            }
            else {
                if (avancer_vers(sim, num, r->carte_cible))
                    gerer_robot(sim, num);       // deja sur la cible
                if (r->charge)
                    r->etat = ETAT_VERS_CENTRE;
            }
            break;

        case ETAT_VERS_CENTRE:
            if (avancer_vers(sim, num, sim->carte_centre))
                gerer_robot(sim, num);
            if (!r->charge)
                r->etat = ETAT_ATTENTE;
            break;
    }
}

void piloter_robots_auto(t_simulation *sim)
{
    int i;
    for (i = 0; i < NB_ROBOTS; i++)
        piloter_robot_auto(sim, i);
}
