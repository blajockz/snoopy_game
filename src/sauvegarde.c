/*
 * sauvegarde.c - Sauvegarde et chargement d'une partie (fichier texte).
 *
 * Exemple de fichier :
 *
 *     PLUMES-SAUVEGARDE 1
 *     niveau 3
 *     vies 2
 *     score 9400
 *     temps 41250                     (ms écoulées dans le niveau)
 *     heros 9 4 0 -1                  (x y, puis direction du regard)
 *     minuteries 41400 41300 42000 1  (balle, flèches, clignotants, visibles)
 *     balles 1
 *     12 3 -1 1                       (x y dx dy, une ligne par balle)
 *     plateau                         (LIGNES lignes de chiffres 0-9)
 *     90000000000000000009
 *     ...
 *     pousses                         (1 = bloc déjà poussé)
 *     ...
 *     fleches                         (direction d'un bloc flèche, 0 à 4)
 *     ...
 *     glisse                          (1 = bloc flèche en mouvement)
 *     ...
 */
#include "sauvegarde.h"

#include <stdio.h>
#include <string.h>

#include "config.h"

#define ENTETE "PLUMES-SAUVEGARDE 1"

int sauvegarde_nom_fichier(const char *nom, char *chemin, size_t taille)
{
    const char *debut = nom;
    size_t longueur;

    while (*debut == ' ') {
        debut++;
    }
    longueur = strlen(debut);
    while (longueur > 0 && debut[longueur - 1] == ' ') {
        longueur--;
    }
    if (longueur == 0 || longueur + strlen(EXTENSION_SAUVEGARDE) + 1 > taille) {
        return 0;
    }
    memcpy(chemin, debut, longueur);
    chemin[longueur] = '\0';
    if (strchr(chemin, '.') == NULL) {          /* pas d'extension : on l'ajoute */
        strcat(chemin, EXTENSION_SAUVEGARDE);
    }
    return 1;
}

/*
 * Écrit une grille de LIGNES x COLONNES chiffres.
 *   IN  f      : fichier ouvert en écriture
 *   IN  titre  : mot écrit avant la grille
 *   IN  grille : valeurs de 0 à 9
 */
static void ecrire_grille(FILE *f, const char *titre,
                          char grille[LIGNES][COLONNES])
{
    int x, y;

    fprintf(f, "%s\n", titre);
    for (y = 0; y < LIGNES; y++) {
        for (x = 0; x < COLONNES; x++) {
            fputc('0' + grille[y][x], f);
        }
        fputc('\n', f);
    }
}

int sauvegarde_ecrire(const char *chemin, const Niveau *n, const Partie *partie)
{
    /* copie modifiable : ecrire_grille() reçoit des tableaux non const */
    static Niveau copie;
    FILE *f = fopen(chemin, "w");
    int i;

    if (f == NULL) {
        return 0;
    }
    copie = *n;
    fprintf(f, "%s\n", ENTETE);
    fprintf(f, "niveau %d\n", n->numero);
    fprintf(f, "vies %d\n", partie->vies);
    fprintf(f, "score %d\n", partie->score);
    fprintf(f, "temps %ld\n", n->temps_ms);
    fprintf(f, "heros %d %d %d %d\n", n->heros.x, n->heros.y,
            n->regard_dx, n->regard_dy);
    fprintf(f, "minuteries %ld %ld %ld %d\n", n->prochaine_balle_ms,
            n->prochaine_fleche_ms, n->prochain_clignotement_ms,
            n->clignotants_visibles);
    fprintf(f, "balles %d\n", n->nb_balles);
    for (i = 0; i < n->nb_balles; i++) {
        fprintf(f, "%d %d %d %d\n", n->balles[i].pos.x, n->balles[i].pos.y,
                n->balles[i].dx, n->balles[i].dy);
    }
    ecrire_grille(f, "plateau", copie.cases);
    ecrire_grille(f, "pousses", copie.deja_pousse);
    ecrire_grille(f, "fleches", copie.fleche);
    ecrire_grille(f, "glisse", copie.glisse);
    return fclose(f) == 0;
}

/*
 * Lit une grille écrite par ecrire_grille().
 *   IN  f      : fichier ouvert en lecture
 *   IN  titre  : mot attendu avant la grille
 *   IN  max    : valeur maximale permise dans la grille
 *   OUT grille : valeurs lues
 *   Renvoie 1 si la grille est complète et valide, 0 sinon.
 */
static int lire_grille(FILE *f, const char *titre, int max,
                       char grille[LIGNES][COLONNES])
{
    char ligne[128];
    int x, y;

    if (fgets(ligne, sizeof ligne, f) == NULL
        || strncmp(ligne, titre, strlen(titre)) != 0) {
        return 0;
    }
    for (y = 0; y < LIGNES; y++) {
        if (fgets(ligne, sizeof ligne, f) == NULL) {
            return 0;
        }
        for (x = 0; x < COLONNES; x++) {
            int v = ligne[x] - '0';

            if (v < 0 || v > max) {
                return 0;
            }
            grille[y][x] = (char)v;
        }
    }
    return 1;
}

/*
 * Contrôle un plateau relu : le héros et les balles ne sont jamais écrits
 * dans le plateau (chiffres 7 et 8 interdits), et le héros doit être sur une
 * case où il peut se trouver.
 *   IN  n : niveau relu
 *   Renvoie 1 si le plateau est cohérent, 0 sinon.
 */
static int plateau_valide(const Niveau *n)
{
    int x, y;
    char sous_heros = n->cases[n->heros.y][n->heros.x];

    for (y = 0; y < LIGNES; y++) {
        for (x = 0; x < COLONNES; x++) {
            if (n->cases[y][x] == CASE_HEROS || n->cases[y][x] == CASE_BALLE) {
                return 0;
            }
        }
    }
    return sous_heros == CASE_VIDE || sous_heros == CASE_CLIGNOTANT;
}

int sauvegarde_lire(const char *chemin, int nb_niveaux, Niveau *n,
                    Partie *partie, char *erreur, size_t taille_erreur)
{
    FILE *f = fopen(chemin, "r");
    char ligne[128], erreur_niveau[200];
    int numero, i, ok = 1;

    if (f == NULL) {
        snprintf(erreur, taille_erreur,
                 "Le fichier \"%s\" est introuvable.", chemin);
        return 0;
    }
    if (fgets(ligne, sizeof ligne, f) == NULL
        || strncmp(ligne, ENTETE, strlen(ENTETE)) != 0
        || fscanf(f, " niveau %d", &numero) != 1
        || numero < 1 || numero > nb_niveaux) {
        fclose(f);
        snprintf(erreur, taille_erreur,
                 "\"%s\" n'est pas une sauvegarde de PLUMES valide.", chemin);
        return 0;
    }

    /* on part du niveau d'origine (nom, ...), puis on applique la sauvegarde */
    if (!niveau_charger(n, numero, erreur_niveau, sizeof erreur_niveau)) {
        fclose(f);
        snprintf(erreur, taille_erreur, "%s", erreur_niveau);
        return 0;
    }
    ok = fscanf(f, " vies %d", &partie->vies) == 1
      && fscanf(f, " score %d", &partie->score) == 1
      && fscanf(f, " temps %ld", &n->temps_ms) == 1
      && fscanf(f, " heros %d %d %d %d", &n->heros.x, &n->heros.y,
                &n->regard_dx, &n->regard_dy) == 4
      && fscanf(f, " minuteries %ld %ld %ld %d", &n->prochaine_balle_ms,
                &n->prochaine_fleche_ms, &n->prochain_clignotement_ms,
                &n->clignotants_visibles) == 4
      && fscanf(f, " balles %d", &n->nb_balles) == 1
      && n->nb_balles >= 0 && n->nb_balles <= BALLES_MAX;
    for (i = 0; ok && i < n->nb_balles; i++) {
        Balle *b = &n->balles[i];

        ok = fscanf(f, " %d %d %d %d", &b->pos.x, &b->pos.y, &b->dx, &b->dy) == 4
          && niveau_dans_plateau(b->pos.x, b->pos.y)
          && (b->dx == 1 || b->dx == -1) && (b->dy == 1 || b->dy == -1);
    }
    if (ok) {
        /* fin de la dernière ligne lue par fscanf, puis les quatre grilles */
        ok = fgets(ligne, sizeof ligne, f) != NULL
          && lire_grille(f, "plateau", 9, n->cases)
          && lire_grille(f, "pousses", 1, n->deja_pousse)
          && lire_grille(f, "fleches", DIR_DROITE, n->fleche)
          && lire_grille(f, "glisse", 1, n->glisse);
    }
    fclose(f);

    ok = ok && partie->vies > 0
            && n->temps_ms >= 0 && n->temps_ms < TEMPS_NIVEAU_MS
            && niveau_dans_plateau(n->heros.x, n->heros.y)
            && plateau_valide(n);
    if (!ok) {
        snprintf(erreur, taille_erreur,
                 "La sauvegarde \"%s\" est incomplète ou abîmée.", chemin);
        return 0;
    }
    niveau_compter_oiseaux(n);
    return 1;
}
