#ifndef AFFICHAGE_H
#define AFFICHAGE_H

#include "jeu.h"
#include "niveau.h"
#include "scores.h"
#include "terminal.h"

#define AFF_VIDE             "· "
#define AFF_HEROS            "☺ "
#define AFF_BALLE            "● "
#define AFF_OISEAU           "♫ "
#define AFF_CASSABLE         "▒▒"
#define AFF_PIEGE            "♣ "
#define AFF_INVINCIBLE       "██"
#define AFF_CLIGNOTANT       "◙◙"
#define AFF_CLIGNOTANT_ABSENT "░░"
#define AFF_POUSSABLE        "▬▬"
#define AFF_FLECHE_NEUVE     "◄►"
#define AFF_FLECHE_HAUT      "▲▲"
#define AFF_FLECHE_BAS       "▼▼"
#define AFF_FLECHE_GAUCHE    "◄◄"
#define AFF_FLECHE_DROITE    "►►"

#define SYMBOLE_VIE          "♥"
#define SYMBOLE_OISEAU       "♫"
#define SYMBOLE_CHOIX        "►"

enum {
    MENU_REGLES,
    MENU_PARTIE,
    MENU_CHARGER,
    MENU_MOT_DE_PASSE,
    MENU_SCORES,
    MENU_QUITTER,
    MENU_NB_CHOIX
};

typedef struct {
    int         total;
    int         vies;
    int         score;
    int         en_pause;
    const char *mot_de_passe;
    const char *message;
    Couleur     couleur_message;
} Hud;

void afficher_plateau(const Niveau *n, const Hud *hud);

void ecran_menu(int nb_niveaux, int selection, const Score *record);

void ecran_regles(void);

void ecran_saisie(const char *titre, const char *explication,
                  const char *question);

void ecran_scores(const Score scores[], int nb, int rang_surligne);

void ecran_fin_niveau(const Niveau *n, int total, const Bilan *bilan,
                      const Partie *partie, const char *mdp_suivant);

void ecran_fin_partie(int victoire, int niveau_atteint, const Partie *partie,
                      int record);

void ecran_message(const char *titre, const char *texte);

#endif
