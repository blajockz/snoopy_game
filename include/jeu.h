#ifndef JEU_H
#define JEU_H

#include "niveau.h"

typedef enum {
    FIN_GAGNE,
    FIN_PERDU,
    FIN_ABANDON,
    FIN_SAUVEGARDE
} FinNiveau;

typedef struct {
    int vies;
    int score;
} Partie;

typedef struct {
    long temps_restant_ms;
    int  points;
} Bilan;

FinNiveau jeu_jouer_niveau(Niveau *n, int total, Partie *partie, Bilan *bilan);

#endif
