/*
 * niveau.c - Chargement et validation des niveaux, mots de passe.
 *
 * Format d'un fichier niveau (niveaux/niveauN.txt) :
 *
 *     ; une ligne qui commence par ';' est un commentaire
 *     nom=Premiers pas
 *     90000000000000000009
 *     ...                      (LIGNES lignes de COLONNES chiffres)
 *
 * Chiffres : 0 vide, 1 cassable, 2 flèche, 3 piège, 4 invincible,
 *            5 clignotant, 6 poussable, 7 héros, 8 balle, 9 oiseau.
 *
 * Mots de passe : niveaux/mots_de_passe.txt, une ligne par niveau, dans
 * l'ordre (ligne 1 = niveau 1).
 */
#include "niveau.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

/* Dossiers essayés pour trouver les niveaux : selon l'IDE, l'exécutable
 * n'est pas toujours lancé depuis la racine du projet. */
static const char *const DOSSIERS[] = {
    "niveaux/", "../niveaux/", "../../niveaux/"
};
#define NB_DOSSIERS (sizeof DOSSIERS / sizeof DOSSIERS[0])

/*
 * Ouvre un fichier du dossier des niveaux.
 *   IN  nom : nom du fichier (sans le dossier)
 *   Renvoie le fichier ouvert en lecture, ou NULL s'il est introuvable.
 */
static FILE *ouvrir_dans_niveaux(const char *nom)
{
    char chemin[CHEMIN_MAX];
    size_t i;

    for (i = 0; i < NB_DOSSIERS; i++) {
        FILE *f;

        snprintf(chemin, sizeof chemin, "%s%s", DOSSIERS[i], nom);
        f = fopen(chemin, "r");
        if (f != NULL) {
            return f;
        }
    }
    return NULL;
}

/*
 * Ouvre le fichier d'un niveau.
 *   IN  numero : numéro du niveau
 *   Renvoie le fichier ouvert, ou NULL.
 */
static FILE *ouvrir_niveau(int numero)
{
    char nom[32];

    snprintf(nom, sizeof nom, "niveau%d.txt", numero);
    return ouvrir_dans_niveaux(nom);
}

int niveau_compter(void)
{
    int n = 0;

    while (n < NIVEAUX_MAX) {
        FILE *f = ouvrir_niveau(n + 1);

        if (f == NULL) {
            break;
        }
        fclose(f);
        n++;
    }
    return n;
}

int niveau_dans_plateau(int x, int y)
{
    return x >= 0 && y >= 0 && x < COLONNES && y < LIGNES;
}

void niveau_compter_oiseaux(Niveau *n)
{
    int x, y;

    n->oiseaux_restants = 0;
    for (y = 0; y < LIGNES; y++) {
        for (x = 0; x < COLONNES; x++) {
            if (n->cases[y][x] == CASE_OISEAU) {
                n->oiseaux_restants++;
            }
        }
    }
}

/*
 * Vérifie, par un parcours en largeur (BFS) depuis le héros, que chaque
 * oiseau peut être atteint. Seuls les blocs définitifs (invincibles et
 * pièges) sont considérés comme infranchissables : les autres peuvent être
 * cassés, poussés ou disparaître.
 *   IN  n : niveau chargé
 *   Renvoie 1 si tous les oiseaux sont accessibles, 0 sinon.
 */
static int oiseaux_accessibles(const Niveau *n)
{
    static const int DX[4] = { 1, -1, 0, 0 };
    static const int DY[4] = { 0, 0, 1, -1 };
    Position file[LIGNES * COLONNES];
    char vu[LIGNES][COLONNES];
    int tete = 0, queue = 0, trouves = 0;

    memset(vu, 0, sizeof vu);
    file[queue++] = n->heros;
    vu[n->heros.y][n->heros.x] = 1;
    while (tete < queue) {
        Position p = file[tete++];
        int d;

        if (n->cases[p.y][p.x] == CASE_OISEAU) {
            trouves++;
        }
        for (d = 0; d < 4; d++) {
            int x = p.x + DX[d];
            int y = p.y + DY[d];

            if (niveau_dans_plateau(x, y) && !vu[y][x]
                && n->cases[y][x] != CASE_INVINCIBLE
                && n->cases[y][x] != CASE_PIEGE) {
                vu[y][x] = 1;
                file[queue].x = x;
                file[queue].y = y;
                queue++;
            }
        }
    }
    return trouves == n->oiseaux_restants;
}

/*
 * Place les minuteries et l'état initial d'un niveau neuf.
 *   IN/OUT n : niveau dont le plateau vient d'être lu
 */
static void preparer_nouvelle_tentative(Niveau *n)
{
    n->temps_ms = 0;
    n->prochaine_balle_ms = BALLE_MS;
    n->prochaine_fleche_ms = FLECHE_MS;
    n->prochain_clignotement_ms = CLIGNOTEMENT_MS;
    n->clignotants_visibles = 1;
    n->regard_dx = 0;
    n->regard_dy = -1;
}

int niveau_charger(Niveau *n, int numero, char *erreur, size_t taille_erreur)
{
    FILE *f = ouvrir_niveau(numero);
    char ligne[256];
    int nb_heros = 0;
    int y = 0, x;

    erreur[0] = '\0';
    if (f == NULL) {
        snprintf(erreur, taille_erreur,
                 "fichier niveaux/niveau%d.txt introuvable "
                 "(lancez le jeu depuis le dossier du projet)", numero);
        return 0;
    }

    memset(n, 0, sizeof *n);
    n->numero = numero;
    snprintf(n->nom, sizeof n->nom, "Niveau %d", numero);

    while (fgets(ligne, sizeof ligne, f) != NULL) {
        size_t longueur;

        ligne[strcspn(ligne, "\r\n")] = '\0';
        longueur = strlen(ligne);
        if (longueur == 0 || ligne[0] == ';') {
            continue;
        }
        if (strncmp(ligne, "nom=", 4) == 0) {
            snprintf(n->nom, sizeof n->nom, "%.63s", ligne + 4);
            continue;
        }

        /* --- une ligne du plateau : exactement COLONNES chiffres --- */
        if (y >= LIGNES || longueur != COLONNES) {
            snprintf(erreur, taille_erreur,
                     "niveau %d : le plateau doit faire %d lignes de %d "
                     "chiffres (ligne %d incorrecte)", numero, LIGNES,
                     COLONNES, y + 1);
            fclose(f);
            return 0;
        }
        for (x = 0; x < COLONNES; x++) {
            int code = ligne[x] - '0';

            if (code < 0 || code > 9) {
                snprintf(erreur, taille_erreur,
                         "niveau %d : caractère '%c' interdit (ligne %d, "
                         "colonne %d) : seuls les chiffres 0 à 9 sont permis",
                         numero, ligne[x], y + 1, x + 1);
                fclose(f);
                return 0;
            }
            if (code == CASE_HEROS) {
                n->heros.x = x;
                n->heros.y = y;
                nb_heros++;
                code = CASE_VIDE;
            } else if (code == CASE_BALLE) {
                if (n->nb_balles >= BALLES_MAX) {
                    snprintf(erreur, taille_erreur,
                             "niveau %d : %d balles au maximum", numero,
                             BALLES_MAX);
                    fclose(f);
                    return 0;
                }
                /* première balle vers le bas à droite, la seconde vers le
                 * bas à gauche : leurs trajets ne se superposent pas */
                n->balles[n->nb_balles].pos.x = x;
                n->balles[n->nb_balles].pos.y = y;
                n->balles[n->nb_balles].dx = (n->nb_balles == 0) ? 1 : -1;
                n->balles[n->nb_balles].dy = 1;
                n->nb_balles++;
                code = CASE_VIDE;
            }
            n->cases[y][x] = (char)code;
        }
        y++;
    }
    fclose(f);

    /* --- validation --- */
    if (y != LIGNES) {
        snprintf(erreur, taille_erreur,
                 "niveau %d : %d lignes trouvées au lieu de %d", numero, y,
                 LIGNES);
        return 0;
    }
    niveau_compter_oiseaux(n);
    if (nb_heros != 1 || n->oiseaux_restants != OISEAUX_PAR_NIVEAU) {
        snprintf(erreur, taille_erreur,
                 "niveau %d : il faut exactement un héros (7) et %d oiseaux "
                 "(9) ; trouvé : %d héros, %d oiseaux", numero,
                 OISEAUX_PAR_NIVEAU, nb_heros, n->oiseaux_restants);
        return 0;
    }
    if (!oiseaux_accessibles(n)) {
        snprintf(erreur, taille_erreur,
                 "niveau %d : un oiseau est enfermé (murs ou pièges)", numero);
        return 0;
    }
    preparer_nouvelle_tentative(n);
    return 1;
}

/*
 * Copie un mot de passe en majuscules, sans les espaces autour.
 *   IN  source : texte d'origine
 *   OUT dest   : texte nettoyé
 *   IN  taille : taille du tampon `dest`
 */
static void normaliser(const char *source, char *dest, size_t taille)
{
    size_t i = 0;

    while (*source == ' ' || *source == '\t') {
        source++;
    }
    while (*source != '\0' && *source != '\r' && *source != '\n'
           && i + 1 < taille) {
        dest[i++] = (char)toupper((unsigned char)*source++);
    }
    while (i > 0 && (dest[i - 1] == ' ' || dest[i - 1] == '\t')) {
        i--;
    }
    dest[i] = '\0';
}

int niveau_mot_de_passe(int numero, char *mdp, size_t taille)
{
    FILE *f = ouvrir_dans_niveaux(FICHIER_MOTS_DE_PASSE);
    char ligne[128];
    int n = 0;

    mdp[0] = '\0';
    if (f == NULL) {
        return 0;
    }
    while (fgets(ligne, sizeof ligne, f) != NULL) {
        if (++n == numero) {
            normaliser(ligne, mdp, taille);
            break;
        }
    }
    fclose(f);
    return mdp[0] != '\0';
}

int niveau_depuis_mot_de_passe(const char *mdp)
{
    char voulu[MOT_DE_PASSE_MAX + 1];
    char code[MOT_DE_PASSE_MAX + 1];
    int numero;
    int total = niveau_compter();

    normaliser(mdp, voulu, sizeof voulu);
    if (voulu[0] == '\0') {
        return 0;
    }
    for (numero = 1; numero <= total; numero++) {
        if (niveau_mot_de_passe(numero, code, sizeof code)
            && strcmp(code, voulu) == 0) {
            return numero;
        }
    }
    return 0;
}
