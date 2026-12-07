/*
 * terminal.h - Couche d'abstraction du terminal (Windows / Linux / macOS).
 *
 * Le C standard ne sait ni lire une touche sans attendre "Entrée", ni mesurer
 * le temps en millisecondes, ni effacer l'écran. Ce module cache les
 * différences entre systèmes : le reste du jeu n'utilise que ces fonctions.
 */
#ifndef TERMINAL_H
#define TERMINAL_H

#include <stddef.h>

/* Codes renvoyés par term_lire_touche() pour les touches spéciales.
 * Les touches "normales" sont renvoyées sous forme de caractère minuscule. */
#define TOUCHE_AUCUNE   0
#define TOUCHE_HAUT     1000
#define TOUCHE_BAS      1001
#define TOUCHE_GAUCHE   1002
#define TOUCHE_DROITE   1003
#define TOUCHE_ENTREE   1004
#define TOUCHE_ECHAP    1005
#define TOUCHE_AUTRE    1006

/* Styles d'affichage. Chaque style est complet (il remet d'abord tout à
 * zéro) : un fond coloré ne « déborde » donc jamais sur la suite. Le thème
 * de l'interface est violet (palette 256 couleurs). */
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
    /* --- thème violet --- */
    COULEUR_TEXTE,          /* texte courant (lavande clair)              */
    COULEUR_DISCRET,        /* texte secondaire                           */
    COULEUR_CADRE,          /* bordures des panneaux                      */
    COULEUR_ACCENT,         /* titres, éléments mis en avant              */
    COULEUR_MUR,            /* murs du plateau                            */
    COULEUR_SOL,            /* cases vides du plateau                     */
    COULEUR_ORANGE,         /* dangers errants                            */
    COULEUR_PIEGE_OFF,      /* piège rentré                               */
    COULEUR_ARGENT,         /* 2e place des scores                        */
    COULEUR_BRONZE,         /* 3e place des scores                        */
    COULEUR_BARRE,          /* barre de titre : texte sur fond violet     */
    COULEUR_BARRE_DOUX,     /* barre de titre : texte secondaire          */
    COULEUR_SELECTION,      /* ligne sélectionnée d'un menu               */
    COULEUR_OMBRE,          /* ombre du logo                              */
    COULEUR_DEGRADE_1,      /* dégradé du logo, du plus foncé ...         */
    COULEUR_DEGRADE_2,
    COULEUR_DEGRADE_3,
    COULEUR_DEGRADE_4,
    COULEUR_DEGRADE_5,
    COULEUR_DEGRADE_6,      /* ... au plus clair                          */
    COULEUR_TOUCHE          /* nom d'une touche dans les aides ([P])       */
} Couleur;

/*
 * Prépare le terminal (couleurs, UTF-8, clavier sans attente d'Entrée).
 *   Renvoie 1 si tout va bien, 0 si le programme n'est pas lancé dans un
 *   terminal interactif (entrée ou sortie redirigée).
 */
int  term_init(void);

/*
 * Remet le terminal dans son état d'origine. Appelée automatiquement à la
 * fin du programme (atexit).
 */
void term_restaurer(void);

/*
 * Lit une touche SANS bloquer.
 *   Renvoie TOUCHE_AUCUNE si rien n'a été tapé, un code TOUCHE_xxx pour une
 *   touche spéciale, sinon le caractère tapé en minuscule.
 */
int  term_lire_touche(void);

/*
 * Attend qu'une touche soit tapée.
 *   Renvoie la touche, codée comme pour term_lire_touche().
 */
int  term_attendre_touche(void);

/* Oublie les touches tapées en avance. */
void term_vider_touches(void);

/*
 * Lit une ligne complète au clavier (avec écho), sans le retour à la ligne.
 *   OUT tampon : texte saisi
 *   IN  taille : taille du tampon
 */
void term_lire_ligne(char *tampon, size_t taille);

/*
 * Affichage d'une "image" : elle commence par term_debut_image(), chaque
 * ligne se termine par term_fin_ligne() et l'image par term_fin_image().
 * L'écran est redessiné sur place, sans scintillement.
 * term_effacer() efface tout l'écran ; term_curseur(IN visible) montre (1)
 * ou cache (0) le curseur.
 */
void term_effacer(void);
void term_debut_image(void);
void term_fin_ligne(void);
void term_fin_image(void);
void term_curseur(int visible);

/*
 * Séquence à afficher pour passer dans un style de couleur.
 *   IN  c : style voulu
 *   Renvoie la séquence ANSI, ou "" si le terminal ne gère pas les couleurs.
 */
const char *term_couleur(Couleur c);

/*
 * Temps écoulé depuis le lancement du programme.
 *   Renvoie un nombre de millisecondes.
 */
long term_millis(void);

/*
 * Suspend le programme.
 *   IN  ms : durée de la pause en millisecondes
 */
void term_pause_ms(int ms);

#endif /* TERMINAL_H */
