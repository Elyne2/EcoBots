#ifndef SIMULATION_H_INCLUDED
#define SIMULATION_H_INCLUDED

/* ---------- Constantes de la simulation ---------- */
#define NB_LIGNES 20
#define NB_COLONNES 40
#define NB_ROBOTS 3            // ajoute suite au mail du client : plusieurs robots
#define NB_CATEGORIES 3        // extension : plastique, verre, metal
#define PROBA_APPARITION 3     // chance (en %) qu'un dechet apparaisse a chaque tour
#define MAX_DECHETS 40         // nombre max de dechets presents en meme temps
#define MAX_ESSAIS 100         // nombre max de tirages pour trouver une case libre
#define PAUSE_MS 60            // pause entre deux tours de boucle
#define PERIODE_AUTO 3         // en mode auto, les robots avancent un tour sur 3
#define NB_ZONES_OBSTACLES 14  // extension : nombre de zones d'obstacles en carte aleatoire

/* Modes de pilotage des robots (nouveau besoin) */
#define MODE_MANUEL 0
#define MODE_AUTO 1

/* Etats de l'automate d'un robot en mode automatique (cf. chapitre 11) */
#define ETAT_ATTENTE 0       // pas de dechet a aller chercher
#define ETAT_VERS_DECHET 1   // le robot va chercher le dechet qui lui est attribue
#define ETAT_VERS_CENTRE 2   // le robot ramene son dechet au centre de collecte

/* ---------- Types ---------- */
typedef enum { LIBRE, OBSTACLE, CENTRE, DECHET } t_type_case;

typedef enum { PLASTIQUE, VERRE, METAL } t_categorie;

typedef enum {
    AUCUNE,
    DRONE_HAUT, DRONE_BAS, DRONE_GAUCHE, DRONE_DROITE,
    ROBOT_HAUT, ROBOT_BAS, ROBOT_GAUCHE, ROBOT_DROITE,
    CHOIX_ROBOT_1, CHOIX_ROBOT_2, CHOIX_ROBOT_3,
    CHANGER_MODE,
    QUITTER
} t_commande;

typedef struct position {
    int lig;
    int col;
} t_position;

typedef struct case_reserve {
    t_type_case type;
    int detecte;          // 1 si le drone a repere le dechet
    t_categorie categorie;
    int reserve;          // numero du robot qui va chercher ce dechet, -1 si aucun
} t_case;

typedef struct robot {
    t_position pos;
    int charge;                  // 1 si le robot transporte un dechet
    t_categorie categorie_chargee;
    int etat;                    // etat de l'automate (mode auto)
    t_position cible;            // dechet vise en mode auto
    int carte_cible[NB_LIGNES][NB_COLONNES]; // distances jusqu'a la cible
    int bloque;                  // nb de tours ou le robot n'a pas pu avancer
    int nb_collectes;            // dechets deposes par ce robot
} t_robot;

typedef struct simulation {
    t_case grille[NB_LIGNES][NB_COLONNES];
    t_position drone;
    t_position centre;
    t_robot robots[NB_ROBOTS];
    int robot_actif;       // robot pilote au clavier en mode manuel
    int mode;              // MODE_MANUEL ou MODE_AUTO
    int carte_centre[NB_LIGNES][NB_COLONNES]; // distances jusqu'au centre
    int nb_presents;
    int nb_apparus[NB_CATEGORIES];
    int nb_detectes[NB_CATEGORIES];
    int nb_collectes[NB_CATEGORIES];
    int tour;
    int fin;
} t_simulation;

/* ---------- Sous-programmes du moteur ---------- */
void initialiser_simulation(t_simulation *sim, int carte_aleatoire, int mode);
void charger_carte_fixe(t_simulation *sim);
void generer_carte_aleatoire(t_simulation *sim);
int case_dans_grille(int lig, int col);
int case_accessible(const t_simulation *sim, int lig, int col);
int robot_sur_case(const t_simulation *sim, int lig, int col);
void appliquer_commande(t_simulation *sim, t_commande cmd);
void deplacer_drone(t_simulation *sim, int dlig, int dcol);
void detecter_dechets(t_simulation *sim);
void gerer_robot(t_simulation *sim, int num);
void faire_apparaitre_dechet(t_simulation *sim);
int total_collectes(const t_simulation *sim);
int total_detectes_en_attente(const t_simulation *sim);
void mettre_a_jour(t_simulation *sim);

#endif // SIMULATION_H_INCLUDED
