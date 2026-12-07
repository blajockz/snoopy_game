/*
 * affichage.h - Tout ce qui est dessiné à l'écran : plateau de jeu, menus et
 *               écrans d'information. Ce module ne modifie jamais l'état du
 *               jeu : il ne fait qu'afficher.
 *
 * Une case du plateau occupe DEUX colonnes à l'écran (un caractère de
 * terminal est deux fois plus haut que large) : les chaînes AFF_xxx font donc
 * deux colonnes. Pour changer l'apparence d'un élément, il suffit de changer
 * sa chaîne ici ; ses couleurs se règlent dans affichage.c (aspect_case) et
 * dans terminal.c (tableau CODES_COULEUR).
 */
#ifndef AFFICHAGE_H
#define AFFICHAGE_H

#include "jeu.h"
#include "niveau.h"
#include "scores.h"
#include "terminal.h"

/* ---- Apparence des cases (2 colonnes chacune) -------------------------- */
#define AFF_VIDE             "· "
#define AFF_HEROS            "☺ "
#define AFF_BALLE            "● "
#define AFF_OISEAU           "♫ "
#define AFF_CASSABLE         "▒▒"
#define AFF_PIEGE            "♣ "
#define AFF_INVINCIBLE       "██"
#define AFF_CLIGNOTANT       "◙◙"     /* bloc 5 présent                      */
#define AFF_CLIGNOTANT_ABSENT "░░"    /* bloc 5 disparu : on peut passer     */
#define AFF_POUSSABLE        "▬▬"
#define AFF_FLECHE_NEUVE     "◄►"     /* bloc flèche jamais poussé           */
#define AFF_FLECHE_HAUT      "▲▲"     /* bloc flèche lancé, selon sa direction */
#define AFF_FLECHE_BAS       "▼▼"
#define AFF_FLECHE_GAUCHE    "◄◄"
#define AFF_FLECHE_DROITE    "►►"

/* ---- Symboles de l'interface ------------------------------------------- */
#define SYMBOLE_VIE          "♥"
#define SYMBOLE_OISEAU       "♫"
#define SYMBOLE_CHOIX        "►"

/* Choix du menu principal, dans l'ordre du cahier des charges (les touches
 * 1 à 6 y mènent directement). */
enum {
    MENU_REGLES,
    MENU_PARTIE,
    MENU_CHARGER,
    MENU_MOT_DE_PASSE,
    MENU_SCORES,
    MENU_QUITTER,
    MENU_NB_CHOIX
};

/* Informations affichées autour du plateau */
typedef struct {
    int         total;              /* nombre de niveaux                     */
    int         vies;
    int         score;
    int         en_pause;
    const char *mot_de_passe;       /* code d'accès du niveau ("" si aucun)  */
    const char *message;            /* "" s'il n'y en a pas                  */
    Couleur     couleur_message;
} Hud;

/*
 * Dessine l'écran de jeu : barre de titre, plateau entouré du cadre-
 * chronomètre, panneau d'état, message et légende.
 *   IN  n   : niveau en cours
 *   IN  hud : informations de partie
 */
void afficher_plateau(const Niveau *n, const Hud *hud);

/*
 * Menu principal.
 *   IN  nb_niveaux : nombre de niveaux disponibles
 *   IN  selection  : choix surligné (MENU_xxx)
 *   IN  record     : meilleur score enregistré, ou NULL s'il n'y en a pas
 */
void ecran_menu(int nb_niveaux, int selection, const Score *record);

/* Règles du jeu. */
void ecran_regles(void);

/*
 * Écran de saisie d'un texte (nom de fichier, mot de passe, nom du joueur).
 * L'écran se termine par la question : l'appelant lit ensuite la réponse
 * avec term_lire_ligne().
 *   IN  titre       : titre de l'écran
 *   IN  explication : texte d'aide affiché dans un cadre
 *   IN  question    : invite affichée juste avant la saisie
 */
void ecran_saisie(const char *titre, const char *explication,
                  const char *question);

/*
 * Tableau des meilleurs scores.
 *   IN  scores        : scores triés
 *   IN  nb            : nombre de scores
 *   IN  rang_surligne : rang à mettre en évidence (0 = aucun)
 */
void ecran_scores(const Score scores[], int nb, int rang_surligne);

/*
 * Bilan d'un niveau réussi, avec le code d'accès du niveau suivant.
 *   IN  n           : niveau terminé
 *   IN  total       : nombre de niveaux
 *   IN  bilan       : temps restant et points gagnés
 *   IN  partie      : vies et score total
 *   IN  mdp_suivant : code d'accès du niveau suivant ("" s'il n'y en a pas)
 */
void ecran_fin_niveau(const Niveau *n, int total, const Bilan *bilan,
                      const Partie *partie, const char *mdp_suivant);

/*
 * Fin de partie : victoire ou Game Over.
 *   IN  victoire       : 1 si tous les niveaux sont réussis
 *   IN  niveau_atteint : dernier niveau joué
 *   IN  partie         : score final
 *   IN  record         : 1 si le score entre au tableau (l'écran se termine
 *                        alors par l'invite de saisie du nom)
 */
void ecran_fin_partie(int victoire, int niveau_atteint, const Partie *partie,
                      int record);

/*
 * Message simple dans un cadre (information ou erreur).
 *   IN  titre : titre de l'écran
 *   IN  texte : message (découpé automatiquement en lignes)
 */
void ecran_message(const char *titre, const char *texte);

#endif /* AFFICHAGE_H */
