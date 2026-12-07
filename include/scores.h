#ifndef SCORES_H
#define SCORES_H

#include "config.h"

typedef struct {
    char nom[NOM_MAX + 1];
    int  score;
    int  niveau;
} Score;

int scores_charger(Score scores[], int max);

int scores_est_qualifie(int score);

int scores_ajouter(const char *nom, int score, int niveau);

#endif
