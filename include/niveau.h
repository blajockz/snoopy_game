/*
 * niveau.h - Le plateau de jeu : sa représentation en mémoire, son
 *            chargement depuis un fichier texte et les mots de passe.
 *
 * Un niveau est une matrice de LIGNES x COLONNES cases. Dans les fichiers
 * (niveaux/niveauN.txt), chaque case est un chiffre de 0 à 9 (voir TypeCase).
 */
#ifndef NIVEAU_H
#define NIVEAU_H

#include <stddef.h>

#include "config.h"

/* Identifiants des éléments du décor, tels qu'écrits dans les fichiers. */
typedef enum {
    CASE_VIDE        = 0,   /* case libre                                     */
    CASE_CASSABLE    = 1,   /* bloc qu'on casse avec la touche C              */
    CASE_FLECHE      = 2,   /* bloc poussé une fois, glisse jusqu'à un obstacle */
    CASE_PIEGE       = 3,   /* bloc piégé : le toucher tue                    */
    CASE_INVINCIBLE  = 4,   /* bloc indestructible (mur)                      */
    CASE_CLIGNOTANT  = 5,   /* bloc qui disparaît / réapparaît régulièrement  */
    CASE_POUSSABLE   = 6,   /* bloc poussé d'une case, une seule fois         */
    CASE_HEROS       = 7,   /* position de départ du héros (fichier seulement) */
    CASE_BALLE       = 8,   /* position de départ d'une balle (fichier seul.) */
    CASE_OISEAU      = 9    /* oiseau à récupérer                             */
} TypeCase;

/* Directions possibles d'un bloc flèche (0 = jamais poussé). */
typedef enum {
    DIR_AUCUNE,
    DIR_HAUT,
    DIR_BAS,
    DIR_GAUCHE,
    DIR_DROITE
} Direction;

typedef struct {
    int x;      /* colonne : 0 (gauche) à COLONNES - 1 */
    int y;      /* ligne   : 0 (haut)   à LIGNES - 1   */
} Position;

/* Une balle : elle se déplace uniquement en diagonale (dx, dy = +1 ou -1). */
typedef struct {
    Position pos;
    int      dx, dy;
} Balle;

/* État complet d'un niveau en cours de partie. C'est exactement ce qui est
 * écrit dans un fichier de sauvegarde. */
typedef struct {
    int      numero;                            /* numéro du niveau (1 = premier) */
    char     nom[64];                           /* nom affiché                    */

    char     cases[LIGNES][COLONNES];           /* contenu (TypeCase)             */
    char     deja_pousse[LIGNES][COLONNES];     /* 1 : bloc 2 ou 6 déjà poussé    */
    char     fleche[LIGNES][COLONNES];          /* direction d'un bloc 2 (Direction) */
    char     glisse[LIGNES][COLONNES];          /* 1 : bloc 2 en train de glisser */

    Position heros;                             /* position du héros              */
    int      regard_dx, regard_dy;              /* dernière direction demandée    */
    Balle    balles[BALLES_MAX];
    int      nb_balles;
    int      oiseaux_restants;

    long     temps_ms;                          /* temps écoulé dans le niveau    */
    long     prochaine_balle_ms;                /* minuteries, sur l'horloge      */
    long     prochaine_fleche_ms;               /* du niveau (temps_ms)           */
    long     prochain_clignotement_ms;
    int      clignotants_visibles;              /* 1 : les blocs 5 sont présents  */
} Niveau;

/*
 * Charge le fichier niveaux/niveau<numero>.txt et prépare le niveau pour
 * une nouvelle tentative (chronomètre à 0).
 *   IN  numero        : numéro du niveau (1, 2, ...)
 *   OUT n             : niveau rempli
 *   OUT erreur        : message d'explication si le chargement échoue
 *   IN  taille_erreur : taille du tampon `erreur`
 *   Renvoie 1 si tout va bien, 0 en cas d'erreur.
 */
int niveau_charger(Niveau *n, int numero, char *erreur, size_t taille_erreur);

/*
 * Compte les niveaux disponibles (niveau1.txt, niveau2.txt, ... sans trou).
 *   Renvoie le nombre de niveaux (0 si le dossier est introuvable).
 */
int niveau_compter(void);

/*
 * Recalcule le nombre d'oiseaux restants à partir du plateau.
 *   IN/OUT n : niveau dont le champ oiseaux_restants est mis à jour
 */
void niveau_compter_oiseaux(Niveau *n);

/*
 * Indique si une position est à l'intérieur du plateau.
 *   IN  x, y : colonne et ligne
 *   Renvoie 1 si la case existe, 0 sinon.
 */
int niveau_dans_plateau(int x, int y);

/*
 * Donne le mot de passe (code d'accès direct) d'un niveau.
 *   IN  numero : numéro du niveau
 *   OUT mdp    : mot de passe, en majuscules
 *   IN  taille : taille du tampon `mdp`
 *   Renvoie 1 si le niveau a un mot de passe, 0 sinon.
 */
int niveau_mot_de_passe(int numero, char *mdp, size_t taille);

/*
 * Cherche le niveau correspondant à un mot de passe (majuscules et
 * minuscules confondues, espaces ignorés au début et à la fin).
 *   IN  mdp : mot de passe saisi par le joueur
 *   Renvoie le numéro du niveau, ou 0 si le mot de passe est inconnu.
 */
int niveau_depuis_mot_de_passe(const char *mdp);

#endif /* NIVEAU_H */
