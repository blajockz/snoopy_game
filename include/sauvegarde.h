/*
 * sauvegarde.h - Sauvegarde et chargement d'une partie (fichier texte).
 *
 * Le fichier contient tout ce qu'il faut pour reprendre exactement la partie :
 * numéro du niveau, vies, score, temps écoulé, position du héros et des
 * balles, plateau restant (avec les mêmes chiffres que les fichiers de
 * niveaux) et état des blocs (déjà poussés, en train de glisser...).
 */
#ifndef SAUVEGARDE_H
#define SAUVEGARDE_H

#include <stddef.h>

#include "jeu.h"
#include "niveau.h"

/*
 * Complète un nom de fichier saisi par le joueur : ajoute l'extension
 * EXTENSION_SAUVEGARDE s'il n'en a pas.
 *   IN  nom    : nom saisi
 *   OUT chemin : nom de fichier à utiliser
 *   IN  taille : taille du tampon `chemin`
 *   Renvoie 1 si le nom est utilisable, 0 s'il est vide.
 */
int sauvegarde_nom_fichier(const char *nom, char *chemin, size_t taille);

/*
 * Écrit l'état de la partie dans un fichier.
 *   IN  chemin : nom du fichier
 *   IN  n      : niveau en cours
 *   IN  partie : vies et score
 *   Renvoie 1 si l'écriture a réussi, 0 sinon.
 */
int sauvegarde_ecrire(const char *chemin, const Niveau *n, const Partie *partie);

/*
 * Relit une partie sauvegardée.
 *   IN  chemin        : nom du fichier
 *   IN  nb_niveaux    : nombre de niveaux existants (contrôle du numéro)
 *   OUT n             : niveau dans l'état où il a été sauvegardé
 *   OUT partie        : vies et score
 *   OUT erreur        : explication si le fichier est absent ou abîmé
 *   IN  taille_erreur : taille du tampon `erreur`
 *   Renvoie 1 si tout va bien, 0 sinon.
 */
int sauvegarde_lire(const char *chemin, int nb_niveaux, Niveau *n,
                    Partie *partie, char *erreur, size_t taille_erreur);

#endif /* SAUVEGARDE_H */
