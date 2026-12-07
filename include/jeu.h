/*
 * jeu.h - Déroulement d'un niveau (boucle de jeu en temps réel).
 */
#ifndef JEU_H
#define JEU_H

#include "niveau.h"

/* Façons dont un niveau peut se terminer */
typedef enum {
    FIN_GAGNE,          /* les 4 oiseaux sont récupérés                    */
    FIN_PERDU,          /* plus aucune vie : Game Over                     */
    FIN_ABANDON,        /* le joueur retourne au menu (Échap)              */
    FIN_SAUVEGARDE      /* le joueur a appuyé sur S : sauvegarder et quitter */
} FinNiveau;

/* Ce qui est conservé d'un niveau à l'autre */
typedef struct {
    int vies;
    int score;
} Partie;

/* Résumé d'un niveau réussi */
typedef struct {
    long temps_restant_ms;  /* temps qu'il restait au chronomètre           */
    int  points;            /* points gagnés = secondes restantes x 100     */
} Bilan;

/*
 * Joue un niveau jusqu'à sa fin. Le niveau peut être neuf (chronomètre à 0)
 * ou repris d'une sauvegarde : la partie continue là où elle en était.
 * Quand le héros perd une vie, le niveau recommence depuis son fichier.
 *   IN/OUT n      : niveau en cours (son état évolue pendant la partie)
 *   IN     total  : nombre total de niveaux (pour l'affichage)
 *   IN/OUT partie : vies et score, mis à jour
 *   OUT    bilan  : rempli si le niveau est gagné
 *   Renvoie la façon dont le niveau s'est terminé.
 */
FinNiveau jeu_jouer_niveau(Niveau *n, int total, Partie *partie, Bilan *bilan);

#endif /* JEU_H */
