#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "affichage.h"
#include "config.h"
#include "jeu.h"
#include "niveau.h"
#include "sauvegarde.h"
#include "scores.h"
#include "terminal.h"

static void afficher_message(const char *titre, const char *texte)
{
    ecran_message(titre, texte);
    term_vider_touches();
    term_attendre_touche();
}

static void afficher_scores(int rang_surligne)
{
    Score scores[SCORES_MAX];
    int nb = scores_charger(scores, SCORES_MAX);

    ecran_scores(scores, nb, rang_surligne);
    term_attendre_touche();
}

static int demander(const char *titre, const char *explication,
                    const char *question, char *reponse, size_t taille)
{
    size_t i;

    ecran_saisie(titre, explication, question);
    term_lire_ligne(reponse, taille);
    for (i = 0; reponse[i] == ' '; i++) {
    }
    return reponse[i] != '\0';
}

static void terminer_partie(int victoire, int niveau_atteint,
                            const Partie *partie)
{
    int record = scores_est_qualifie(partie->score);

    ecran_fin_partie(victoire, niveau_atteint, partie, record);
    if (record) {
        char nom[64];
        int rang;

        term_lire_ligne(nom, sizeof nom);
        rang = scores_ajouter(nom, partie->score, niveau_atteint);
        afficher_scores(rang);
    } else {
        term_vider_touches();
        term_attendre_touche();
    }
}

static void sauvegarder(const Niveau *n, const Partie *partie)
{
    char nom[CHEMIN_MAX], chemin[CHEMIN_MAX], texte[CHEMIN_MAX + 96];

    if (!demander("Sauvegarder la partie",
                  "La partie va être enregistrée dans un fichier texte, puis "
                  "vous reviendrez au menu principal. Pour la reprendre, "
                  "choisissez « Charger une partie » et tapez le même nom.",
                  "Nom du fichier de sauvegarde", nom, sizeof nom)
        || !sauvegarde_nom_fichier(nom, chemin, sizeof chemin)) {
        afficher_message("Sauvegarde annulée",
                         "Aucun fichier n'a été écrit. La partie en cours est "
                         "quittée.");
        return;
    }
    if (sauvegarde_ecrire(chemin, n, partie)) {
        snprintf(texte, sizeof texte, "Partie enregistrée dans le fichier "
                 "« %s ».", chemin);
        afficher_message("Sauvegarde réussie", texte);
    } else {
        snprintf(texte, sizeof texte, "Impossible d'écrire le fichier « %s » "
                 "(nom invalide ou dossier protégé).", chemin);
        afficher_message("Erreur de sauvegarde", texte);
    }
}

static void jouer(Niveau *n, Partie *partie, int nb_niveaux)
{
    char erreur[200], mdp[MOT_DE_PASSE_MAX + 1];
    Bilan bilan;

    for (;;) {
        switch (jeu_jouer_niveau(n, nb_niveaux, partie, &bilan)) {
        case FIN_ABANDON:
            return;
        case FIN_SAUVEGARDE:
            sauvegarder(n, partie);
            return;
        case FIN_PERDU:
            terminer_partie(0, n->numero, partie);
            return;
        case FIN_GAGNE:
            niveau_mot_de_passe(n->numero + 1, mdp, sizeof mdp);
            ecran_fin_niveau(n, nb_niveaux, &bilan, partie, mdp);
            term_attendre_touche();
            if (n->numero >= nb_niveaux) {
                terminer_partie(1, n->numero, partie);
                return;
            }
            if (!niveau_charger(n, n->numero + 1, erreur, sizeof erreur)) {
                afficher_message("Erreur", erreur);
                return;
            }
            break;
        }
    }
}

static void nouvelle_partie(int numero, int nb_niveaux)
{
    static Niveau niveau;
    Partie partie;
    char erreur[200];

    if (!niveau_charger(&niveau, numero, erreur, sizeof erreur)) {
        afficher_message("Erreur", erreur);
        return;
    }
    partie.vies = VIES_DEPART;
    partie.score = 0;
    jouer(&niveau, &partie, nb_niveaux);
}

static void charger_partie(int nb_niveaux)
{
    static Niveau niveau;
    Partie partie;
    char nom[CHEMIN_MAX], chemin[CHEMIN_MAX], erreur[CHEMIN_MAX + 96];

    if (!demander("Charger une partie",
                  "Tapez le nom donné lors de la sauvegarde (touche S en "
                  "jeu). L'extension .sav est ajoutée automatiquement si vous "
                  "n'en mettez pas.",
                  "Nom du fichier de sauvegarde", nom, sizeof nom)
        || !sauvegarde_nom_fichier(nom, chemin, sizeof chemin)) {
        return;
    }
    if (!sauvegarde_lire(chemin, nb_niveaux, &niveau, &partie, erreur,
                         sizeof erreur)) {
        afficher_message("Chargement impossible", erreur);
        return;
    }
    jouer(&niveau, &partie, nb_niveaux);
}

static void entrer_mot_de_passe(int nb_niveaux)
{
    char saisie[64];
    int numero;

    if (!demander("Mot de passe",
                  "Chaque niveau possède un code d'accès, affiché pendant le "
                  "jeu et à la fin du niveau précédent. Le niveau choisi "
                  "démarre avec 3 vies et un score à 0.",
                  "Code d'accès", saisie, sizeof saisie)) {
        return;
    }
    numero = niveau_depuis_mot_de_passe(saisie);
    if (numero == 0) {
        afficher_message("Code inconnu",
                         "Ce code ne correspond à aucun niveau. Vérifiez "
                         "l'orthographe (majuscules et minuscules sont "
                         "acceptées).");
        return;
    }
    nouvelle_partie(numero, nb_niveaux);
}

static int menu_principal(int nb_niveaux, int *selection)
{
    Score scores[SCORES_MAX];
    int nb_scores = scores_charger(scores, SCORES_MAX);

    for (;;) {
        int touche;

        ecran_menu(nb_niveaux, *selection, nb_scores > 0 ? &scores[0] : NULL);
        touche = term_attendre_touche();
        switch (touche) {
        case TOUCHE_HAUT:
            *selection = (*selection + MENU_NB_CHOIX - 1) % MENU_NB_CHOIX;
            break;
        case TOUCHE_BAS:
            *selection = (*selection + 1) % MENU_NB_CHOIX;
            break;
        case TOUCHE_ENTREE:
        case ' ':
            return *selection;
        case TOUCHE_ECHAP:
            return MENU_QUITTER;
        default:
            if (touche >= '1' && touche < '1' + MENU_NB_CHOIX) {
                *selection = touche - '1';
                return *selection;
            }
            break;
        }
    }
}

int main(void)
{
    int nb_niveaux;
    int selection = MENU_PARTIE;

    if (!term_init()) {
        fprintf(stderr, "Ce jeu doit etre lance dans un terminal interactif "
                        "(sans redirection).\n");
        return EXIT_FAILURE;
    }

    nb_niveaux = niveau_compter();
    if (nb_niveaux == 0) {
        afficher_message("Erreur", "Aucun niveau trouvé : le dossier "
                         "\"niveaux\" doit se trouver à côté du programme.");
        term_effacer();
        return EXIT_FAILURE;
    }

    for (;;) {
        switch (menu_principal(nb_niveaux, &selection)) {
        case MENU_REGLES:
            ecran_regles();
            term_attendre_touche();
            break;
        case MENU_PARTIE:
            nouvelle_partie(1, nb_niveaux);
            break;
        case MENU_CHARGER:
            charger_partie(nb_niveaux);
            break;
        case MENU_MOT_DE_PASSE:
            entrer_mot_de_passe(nb_niveaux);
            break;
        case MENU_SCORES:
            afficher_scores(0);
            break;
        default:
            term_effacer();
            printf("%s%s%s Merci d'avoir joué à PLUMES. À bientôt !%s\n",
                   term_couleur(COULEUR_JAUNE), SYMBOLE_OISEAU,
                   term_couleur(COULEUR_ACCENT), term_couleur(COULEUR_NORMAL));
            fflush(stdout);
            return EXIT_SUCCESS;
        }
    }
}
