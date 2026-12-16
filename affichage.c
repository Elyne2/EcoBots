#include <stdio.h>
#include "affichage.h"
#include "affichage_console.h"

/* Ce qui est deja affiche a l'ecran : on ne redessine que les cases qui changent,
   sinon la console clignote. */
static const char *ecran_sym[NB_LIGNES][NB_COLONNES];
static int ecran_coul[NB_LIGNES][NB_COLONNES];


/* Symboles des cases : chacun prend 2 colonnes a l'ecran.
   Les emojis sont ecrits en UTF-8 avec des codes hexadecimaux, pour ne pas
   dependre de l'encodage du fichier source. */
#if AVEC_EMOJIS
static const char SYM_ARBRE[] = "\xF0\x9F\x8C\xB3";   // arbre
static const char SYM_CENTRE[] = "\xF0\x9F\x8F\xA0";  // maison
static const char SYM_DRONE[] = "\xF0\x9F\x9A\x81";   // helicoptere
static const char SYM_ROBOT[] = "\xF0\x9F\xA4\x96";   // robot
static const char *SYM_DECHET[NB_CATEGORIES] = {
    "\xF0\x9F\xA7\x83",   // plastique : brique de jus
    "\xF0\x9F\xAB\x99",   // verre : bocal
    "\xF0\x9F\x94\xA9"    // metal : boulon
};
#else
static const char SYM_ARBRE[] = "##";
static const char SYM_CENTRE[] = "C ";
static const char SYM_DRONE[] = "D ";
static const char SYM_ROBOT[] = "R ";
static const char *SYM_DECHET[NB_CATEGORIES] = {"P ", "V ", "M "};
#endif
static const char SYM_LIBRE[] = ". ";
static const int COULEUR_CATEGORIE[NB_CATEGORIES] = {YELLOW, LIGHTCYAN, LIGHTMAGENTA};

/* Lit un choix au clavier parmi '1' et '2' */
static int lire_choix_1_2(void)
{
    int c;
    do {
        c = getch();
    } while (c != '1' && c != '2');
    return c - '1';
}

void menu_demarrage(int *mode, int *carte_aleatoire)
{
    SetConsoleOutputCP(65001);   // console en UTF-8 pour afficher les emojis
    clrscr();
    set_color(LIGHTGREEN, BLACK);
    printf("\n   ===== EcoBots : surveillance d'une reserve naturelle =====\n\n");
    set_color(WHITE, BLACK);
    printf("   Le drone (%s) repere les dechets, les robots (%s) les ramassent\n", SYM_DRONE, SYM_ROBOT);
    printf("   et les rapportent au centre de collecte (%s).\n\n", SYM_CENTRE);

    printf("   Mode de pilotage des robots :\n");
    printf("     1 - manuel (vous pilotez un robot a la fois)\n");
    printf("     2 - automatique (les robots se debrouillent seuls)\n");
    printf("   Votre choix : ");
    *mode = lire_choix_1_2() == 0 ? MODE_MANUEL : MODE_AUTO;
    printf("%s\n\n", *mode == MODE_MANUEL ? "manuel" : "automatique");

    printf("   Reserve :\n");
    printf("     1 - carte fixe\n");
    printf("     2 - carte generee aleatoirement\n");
    printf("   Votre choix : ");
    *carte_aleatoire = lire_choix_1_2();
    printf("%s\n", *carte_aleatoire ? "aleatoire" : "fixe");
}

/* Efface l'ecran, dessine le cadre et force le dessin complet de la grille */
void preparer_ecran(void)
{
    int lig, col;

    set_color(WHITE, BLACK);
    clrscr();
    hide_cursor();

    gotoxy(X_GRILLE, 0);
    set_color(LIGHTGREEN, BLACK);
    printf("EcoBots - reserve naturelle");

    set_color(DARKGRAY, BLACK);
    for (col = -1; col <= LARGEUR_CASE * NB_COLONNES; col++) {
        gotoxy(X_GRILLE + col, Y_GRILLE - 1);
        printf("%c", (col == -1 || col == LARGEUR_CASE * NB_COLONNES) ? '+' : '-');
        gotoxy(X_GRILLE + col, Y_GRILLE + NB_LIGNES);
        printf("%c", (col == -1 || col == LARGEUR_CASE * NB_COLONNES) ? '+' : '-');
    }
    for (lig = 0; lig < NB_LIGNES; lig++) {
        gotoxy(X_GRILLE - 1, Y_GRILLE + lig);
        printf("|");
        gotoxy(X_GRILLE + LARGEUR_CASE * NB_COLONNES, Y_GRILLE + lig);
        printf("|");
        for (col = 0; col < NB_COLONNES; col++)
            ecran_sym[lig][col] = NULL;   // case a redessiner
    }
}

/* Touches : ZQSD drone, IJKL robot, 1-3 choix du robot, M mode, Echap quitter */
t_commande lire_commande(void)
{
    int c;

    if (!kbhit())
        return AUCUNE;

    c = getch();
    if (c == 0 || c == 224) {   // touche speciale (fleche...) : on l'ignore
        getch();
        return AUCUNE;
    }

    switch (c) {
        case 'z': case 'Z': return DRONE_HAUT;
        case 's': case 'S': return DRONE_BAS;
        case 'q': case 'Q': return DRONE_GAUCHE;
        case 'd': case 'D': return DRONE_DROITE;
        case 'i': case 'I': return ROBOT_HAUT;
        case 'k': case 'K': return ROBOT_BAS;
        case 'j': case 'J': return ROBOT_GAUCHE;
        case 'l': case 'L': return ROBOT_DROITE;
        case '1': return CHOIX_ROBOT_1;
        case '2': return CHOIX_ROBOT_2;
        case '3': return CHOIX_ROBOT_3;
        case 'm': case 'M': return CHANGER_MODE;
        case 27:  return QUITTER;
        default:  return AUCUNE;
    }
}

/* Choisit le caractere et les couleurs (texte + 16 * fond) d'une case */
static void symbole_case(const t_simulation *sim, int lig, int col, const char **sym, int *coul)
{
    const t_case *pc = &sim->grille[lig][col];
    int num = robot_sur_case(sim, lig, col);
    int texte, fond = BLACK;

    if (sim->drone.lig == lig && sim->drone.col == col) {
        *sym = SYM_DRONE;
        texte = LIGHTRED;
    }
    else if (num != -1) {
        *sym = SYM_ROBOT;     // le numero du robot se lit dans le panneau
        // robot pilote en rouge, robot charge en vert
        texte = WHITE;
        fond = DARKGRAY;
        if (sim->robots[num].charge) {
            texte = BLACK;
            fond = LIGHTGREEN;
        }
        if (sim->mode == MODE_MANUEL && num == sim->robot_actif)
            fond = RED;
    }
    else if (pc->type == OBSTACLE) {
        *sym = SYM_ARBRE;
        texte = GREEN;
    }
    else if (pc->type == CENTRE) {
        *sym = SYM_CENTRE;
        texte = WHITE;
        fond = BLUE;
    }
    else if (pc->type == DECHET && pc->detecte) {
        *sym = SYM_DECHET[pc->categorie];
        texte = COULEUR_CATEGORIE[pc->categorie];
    }
    else {
        *sym = SYM_LIBRE;      // zone libre ou dechet pas encore detecte
        texte = DARKGRAY;
    }
    *coul = texte + 16 * fond;
}

void afficher_reserve(const t_simulation *sim)
{
    int lig, col, coul;
    const char *sym;

    for (lig = 0; lig < NB_LIGNES; lig++) {
        for (col = 0; col < NB_COLONNES; col++) {
            symbole_case(sim, lig, col, &sym, &coul);
            if (sym != ecran_sym[lig][col] || coul != ecran_coul[lig][col]) {
                gotoxy(X_GRILLE + LARGEUR_CASE * col, Y_GRILLE + lig);
                set_color(coul % 16, coul / 16);
                printf("%s", sym);
                ecran_sym[lig][col] = sym;
                ecran_coul[lig][col] = coul;
            }
        }
    }
    afficher_panneau(sim);
}

void afficher_panneau(const t_simulation *sim)
{
    int i, y = Y_GRILLE;
    const t_robot *r;
    const char *etat;

    set_color(WHITE, BLACK);
    gotoxy(X_PANNEAU, y++);
    printf("Mode : %-12s  Tour : %-6d", sim->mode == MODE_MANUEL ? "MANUEL" : "AUTOMATIQUE", sim->tour);
    gotoxy(X_PANNEAU, y++);
    if (sim->mode == MODE_MANUEL)
        printf("Robot pilote : %d               ", sim->robot_actif + 1);
    else
        printf("Robots pilotes par l'automate  ");
    y++;

    for (i = 0; i < NB_ROBOTS; i++) {
        r = &sim->robots[i];
        if (sim->mode == MODE_MANUEL)
            etat = "manuel";
        else if (r->etat == ETAT_VERS_DECHET)
            etat = "va au dechet";
        else if (r->etat == ETAT_VERS_CENTRE)
            etat = "retour centre";
        else
            etat = "en attente";
        gotoxy(X_PANNEAU, y++);
        printf("Robot %d : %-14s %-6s %2d", i + 1, etat, r->charge ? "charge" : "vide", r->nb_collectes);
    }
    y++;

    gotoxy(X_PANNEAU, y++);
    printf("Dechets presents  : %-4d", sim->nb_presents);
    gotoxy(X_PANNEAU, y++);
    printf("Detectes a ramasser : %-4d", total_detectes_en_attente(sim));
    gotoxy(X_PANNEAU, y++);
    printf("Collectes         : %-4d", total_collectes(sim));
    gotoxy(X_PANNEAU, y++);
    for (i = 0; i < NB_CATEGORIES; i++) {
        set_color(COULEUR_CATEGORIE[i], BLACK);
        printf("%s:%-3d ", SYM_DECHET[i], sim->nb_collectes[i]);
    }
    y++;

    set_color(DARKGRAY, BLACK);
    gotoxy(X_PANNEAU, y++);
    printf("ZQSD : drone    IJKL : robot");
    gotoxy(X_PANNEAU, y++);
    printf("1 2 3 : choisir le robot");
    gotoxy(X_PANNEAU, y++);
    printf("M : manuel/auto  Echap : quitter");
    gotoxy(X_PANNEAU, y++);
    printf("%s plastique  %s verre  %s metal", SYM_DECHET[0], SYM_DECHET[1], SYM_DECHET[2]);
    gotoxy(X_PANNEAU, y++);
    printf("%s obstacle  %s centre  %s drone", SYM_ARBRE, SYM_CENTRE, SYM_DRONE);
    gotoxy(X_PANNEAU, y++);
    printf("%s rouge : pilote, vert : charge", SYM_ROBOT);
    set_color(WHITE, BLACK);
}

void afficher_statistiques(const t_simulation *sim)
{
    int i;
    const char *noms[NB_CATEGORIES] = {"plastique", "verre", "metal"};

    set_color(WHITE, BLACK);
    clrscr();
    show_cursor();
    printf("\n   ===== Statistiques de la partie =====\n\n");
    printf("   Tours joues : %d\n\n", sim->tour);
    printf("   %-10s %8s %9s %10s\n", "Categorie", "Apparus", "Detectes", "Collectes");
    for (i = 0; i < NB_CATEGORIES; i++)
        printf("   %-10s %8d %9d %10d\n", noms[i], sim->nb_apparus[i], sim->nb_detectes[i], sim->nb_collectes[i]);
    printf("\n   Collectes par robot :");
    for (i = 0; i < NB_ROBOTS; i++)
        printf("  robot %d = %d", i + 1, sim->robots[i].nb_collectes);
    printf("\n   Dechets restes dans la reserve : %d\n", sim->nb_presents);
    printf("\n   Appuyez sur une touche pour quitter.\n");
    getch();
}

void attendre(int ms)
{
    Sleep(ms);
}
