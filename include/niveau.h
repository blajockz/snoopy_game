#ifndef NIVEAU_H
#define NIVEAU_H

#include <stddef.h>

#include "config.h"

typedef enum {
    CASE_VIDE        = 0,
    CASE_CASSABLE    = 1,
    CASE_FLECHE      = 2,
    CASE_PIEGE       = 3,
    CASE_INVINCIBLE  = 4,
    CASE_CLIGNOTANT  = 5,
    CASE_POUSSABLE   = 6,
    CASE_HEROS       = 7,
    CASE_BALLE       = 8,
    CASE_OISEAU      = 9
} TypeCase;

typedef enum {
    DIR_AUCUNE,
    DIR_HAUT,
    DIR_BAS,
    DIR_GAUCHE,
    DIR_DROITE
} Direction;

typedef struct {
    int x;
    int y;
} Position;

typedef struct {
    Position pos;
    int      dx, dy;
} Balle;

typedef struct {
    int      numero;
    char     nom[64];

    char     cases[LIGNES][COLONNES];
    char     deja_pousse[LIGNES][COLONNES];
    char     fleche[LIGNES][COLONNES];
    char     glisse[LIGNES][COLONNES];

    Position heros;
    int      regard_dx, regard_dy;
    Balle    balles[BALLES_MAX];
    int      nb_balles;
    int      oiseaux_restants;

    long     temps_ms;
    long     prochaine_balle_ms;
    long     prochaine_fleche_ms;
    long     prochain_clignotement_ms;
    int      clignotants_visibles;
} Niveau;

int niveau_charger(Niveau *n, int numero, char *erreur, size_t taille_erreur);

int niveau_compter(void);

void niveau_compter_oiseaux(Niveau *n);

int niveau_dans_plateau(int x, int y);

int niveau_mot_de_passe(int numero, char *mdp, size_t taille);

int niveau_depuis_mot_de_passe(const char *mdp);

#endif
