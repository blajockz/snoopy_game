/*
 * config.h - Constantes générales du jeu PLUMES.
 *
 * Tout ce qui est "réglable" est regroupé ici : taille du plateau, vies,
 * chronomètre, barème, vitesses, noms de fichiers. Modifier une valeur puis
 * recompiler suffit : aucun autre fichier n'a besoin d'être touché.
 * (Les caractères et les couleurs d'affichage sont dans affichage.h et
 * terminal.c.)
 */
#ifndef CONFIG_H
#define CONFIG_H

/* ---- Plateau ----------------------------------------------------------- */
#define LIGNES              10      /* hauteur d'un niveau (cases)            */
#define COLONNES            20      /* largeur d'un niveau (cases)            */
#define OISEAUX_PAR_NIVEAU  4       /* oiseaux à récupérer pour gagner        */
#define BALLES_MAX          2       /* nombre maximal de balles par niveau    */
#define NIVEAUX_MAX         20      /* nombre maximal de fichiers niveauN.txt */

/* ---- Règles ------------------------------------------------------------ */
#define VIES_DEPART         3       /* vies au début d'une partie             */
#define TEMPS_NIVEAU_MS     120000L /* temps accordé par niveau : 120 s       */
#define UNITE_TEMPS_MS      2000L   /* une case du cadre-chronomètre = 2 s    */
#define POINTS_PAR_SECONDE  100     /* score d'un niveau = temps restant x 100 */

/* ---- Vitesses (en millisecondes) --------------------------------------- */
#define BALLE_MS            200     /* délai entre deux pas de la balle       */
#define FLECHE_MS           70      /* délai entre deux pas d'un bloc flèche  */
#define CLIGNOTEMENT_MS     2000    /* bloc 5 : durée visible puis invisible  */

/* ---- Fichiers ---------------------------------------------------------- */
#define FICHIER_SCORES      "scores.txt"          /* meilleurs scores       */
#define FICHIER_MOTS_DE_PASSE "mots_de_passe.txt" /* dans le dossier niveaux */
#define EXTENSION_SAUVEGARDE ".sav"     /* ajoutée si le nom n'en a pas     */

/* ---- Tailles de chaînes ------------------------------------------------ */
#define SCORES_MAX          10      /* taille du tableau des meilleurs scores */
#define NOM_MAX             20      /* longueur maximale d'un nom de joueur   */
#define MOT_DE_PASSE_MAX    16      /* longueur maximale d'un mot de passe    */
#define CHEMIN_MAX          128     /* longueur maximale d'un nom de fichier  */

#endif /* CONFIG_H */
