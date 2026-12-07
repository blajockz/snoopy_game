/*
 * scores.c - Lecture / écriture des meilleurs scores.
 *
 * Une ligne par score dans scores.txt :   score;niveau;nom
 */
#include "scores.h"

#include <stdio.h>
#include <string.h>

int scores_charger(Score scores[], int max)
{
    FILE *f = fopen(FICHIER_SCORES, "r");
    char ligne[128];
    int nb = 0;

    if (f == NULL) {
        return 0;
    }
    while (nb < max && fgets(ligne, sizeof ligne, f) != NULL) {
        Score s;

        /* %20[^\n] : au plus NOM_MAX caractères, jusqu'à la fin de la ligne */
        if (sscanf(ligne, "%d;%d;%20[^\r\n]", &s.score, &s.niveau, s.nom) == 3) {
            scores[nb++] = s;
        }
    }
    fclose(f);
    return nb;
}

static int scores_enregistrer(const Score scores[], int nb)
{
    FILE *f = fopen(FICHIER_SCORES, "w");
    int i;

    if (f == NULL) {
        return 0;
    }
    for (i = 0; i < nb; i++) {
        fprintf(f, "%d;%d;%s\n", scores[i].score, scores[i].niveau, scores[i].nom);
    }
    fclose(f);
    return 1;
}

int scores_est_qualifie(int score)
{
    Score scores[SCORES_MAX];
    int nb = scores_charger(scores, SCORES_MAX);

    if (score <= 0) {
        return 0;
    }
    return nb < SCORES_MAX || score > scores[nb - 1].score;
}

/* Copie le nom en retirant ce qui casserait le fichier ou l'affichage. */
static void nettoyer_nom(char *dest, const char *source)
{
    size_t i = 0;

    while (*source == ' ') {
        source++;
    }
    while (*source != '\0' && i < NOM_MAX) {
        unsigned char c = (unsigned char)*source++;

        if (c == ';' || c < 32 || c == 127) {
            continue;
        }
        dest[i++] = (char)c;
    }
    while (i > 0 && dest[i - 1] == ' ') {
        i--;
    }
    dest[i] = '\0';
    if (i == 0) {
        strcpy(dest, "Anonyme");
    }
}

int scores_ajouter(const char *nom, int score, int niveau)
{
    Score scores[SCORES_MAX + 1];
    int nb = scores_charger(scores, SCORES_MAX);
    int rang = 0;
    int i;

    if (score <= 0) {
        return 0;
    }
    /* position d'insertion : après les scores supérieurs ou égaux */
    while (rang < nb && scores[rang].score >= score) {
        rang++;
    }
    if (rang >= SCORES_MAX) {
        return 0;
    }
    for (i = nb; i > rang; i--) {           /* décalage vers le bas */
        scores[i] = scores[i - 1];
    }
    nettoyer_nom(scores[rang].nom, nom);
    scores[rang].score = score;
    scores[rang].niveau = niveau;
    nb++;
    if (nb > SCORES_MAX) {
        nb = SCORES_MAX;
    }
    scores_enregistrer(scores, nb);
    return rang + 1;
}
