#ifndef SAUVEGARDE_H
#define SAUVEGARDE_H

#include <stddef.h>

#include "jeu.h"
#include "niveau.h"

int sauvegarde_nom_fichier(const char *nom, char *chemin, size_t taille);

int sauvegarde_ecrire(const char *chemin, const Niveau *n, const Partie *partie);

int sauvegarde_lire(const char *chemin, int nb_niveaux, Niveau *n,
                    Partie *partie, char *erreur, size_t taille_erreur);

#endif
