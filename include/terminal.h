#ifndef TERMINAL_H
#define TERMINAL_H

#include <stddef.h>

#define TOUCHE_AUCUNE   0
#define TOUCHE_HAUT     1000
#define TOUCHE_BAS      1001
#define TOUCHE_GAUCHE   1002
#define TOUCHE_DROITE   1003
#define TOUCHE_ENTREE   1004
#define TOUCHE_ECHAP    1005
#define TOUCHE_AUTRE    1006

typedef enum {
    COULEUR_NORMAL,
    COULEUR_GRIS,
    COULEUR_ROUGE,
    COULEUR_VERT,
    COULEUR_JAUNE,
    COULEUR_BLEU,
    COULEUR_MAGENTA,
    COULEUR_CYAN,
    COULEUR_GRAS,
    COULEUR_TEXTE,
    COULEUR_DISCRET,
    COULEUR_CADRE,
    COULEUR_ACCENT,
    COULEUR_MUR,
    COULEUR_SOL,
    COULEUR_ORANGE,
    COULEUR_PIEGE_OFF,
    COULEUR_ARGENT,
    COULEUR_BRONZE,
    COULEUR_BARRE,
    COULEUR_BARRE_DOUX,
    COULEUR_SELECTION,
    COULEUR_OMBRE,
    COULEUR_DEGRADE_1,
    COULEUR_DEGRADE_2,
    COULEUR_DEGRADE_3,
    COULEUR_DEGRADE_4,
    COULEUR_DEGRADE_5,
    COULEUR_DEGRADE_6,
    COULEUR_TOUCHE
} Couleur;

int  term_init(void);

void term_restaurer(void);

int  term_lire_touche(void);

int  term_attendre_touche(void);

void term_vider_touches(void);

void term_lire_ligne(char *tampon, size_t taille);

void term_effacer(void);
void term_debut_image(void);
void term_fin_ligne(void);
void term_fin_image(void);
void term_curseur(int visible);

const char *term_couleur(Couleur c);

/* Taille visible de la fenêtre du terminal, en colonnes et en lignes. */
int  term_largeur(void);
int  term_hauteur(void);

long term_millis(void);

void term_pause_ms(int ms);

#endif
