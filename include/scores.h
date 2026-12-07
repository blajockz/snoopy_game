/*
 * scores.h - Tableau des meilleurs scores, sauvegardé dans un fichier texte
 *            (FICHIER_SCORES, une ligne par score : score;niveau;nom).
 */
#ifndef SCORES_H
#define SCORES_H

#include "config.h"

typedef struct {
    char nom[NOM_MAX + 1];
    int  score;
    int  niveau;        /* dernier niveau atteint */
} Score;

/*
 * Lit le fichier des scores, trié du meilleur au moins bon.
 *   OUT scores : tableau rempli
 *   IN  max    : nombre maximal de scores à lire
 *   Renvoie le nombre de scores lus (0 si le fichier n'existe pas encore).
 */
int scores_charger(Score scores[], int max);

/*
 * Indique si un score mérite d'entrer dans le tableau.
 *   IN  score : score de fin de partie
 *   Renvoie 1 si oui, 0 sinon.
 */
int scores_est_qualifie(int score);

/*
 * Ajoute un score au tableau et réécrit le fichier.
 *   IN  nom    : nom du joueur (nettoyé : ';' et caractères de contrôle retirés)
 *   IN  score  : score obtenu
 *   IN  niveau : dernier niveau atteint
 *   Renvoie le rang obtenu (1 = premier), ou 0 si le score n'entre pas.
 */
int scores_ajouter(const char *nom, int score, int niveau);

#endif /* SCORES_H */
