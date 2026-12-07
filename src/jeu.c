/*
 * jeu.c - La boucle de jeu d'un niveau.
 *
 * Le jeu est en TEMPS RÉEL : la balle avance et le chronomètre tourne même si
 * le joueur ne touche à rien. La boucle tourne donc en permanence et, à
 * chaque tour (toutes les TICK_MS millisecondes) :
 *   1. elle lit les touches en attente, sans bloquer ;
 *   2. elle fait avancer l'horloge du niveau, puis la balle, les blocs flèches
 *      lancés et les blocs clignotants dont c'est le moment ;
 *   3. elle teste la victoire (4 oiseaux), les collisions et le temps ;
 *   4. elle redessine l'écran UNIQUEMENT si quelque chose a changé ;
 *   5. elle dort quelques millisecondes pour ne pas monopoliser le processeur.
 *
 * L'horloge du niveau (Niveau.temps_ms) n'avance pas pendant la pause : la
 * balle, les blocs et le chronomètre sont donc figés sans cas particulier.
 */
#include "jeu.h"

#include <stdio.h>
#include <string.h>

#include "affichage.h"
#include "config.h"
#include "terminal.h"

#define TICK_MS     15      /* sommeil entre deux tours de boucle            */
#define DT_MAX_MS   100     /* avance maximale de l'horloge en un seul tour  */
#define MESSAGE_MS  2500    /* durée d'affichage d'un message                */

/* Résultat d'une tentative de déplacement du héros */
typedef enum {
    DEP_RIEN,       /* obstacle : le héros n'a pas bougé                     */
    DEP_BOUGE,      /* le héros a bougé                                      */
    DEP_MORT        /* le héros a touché un bloc piégé                       */
} ResultatDeplacement;

/* État d'un niveau en cours (ce qui ne fait pas partie du Niveau lui-même) */
typedef struct {
    Niveau  *niveau;
    Partie  *partie;
    int      total;                         /* nombre de niveaux            */
    int      en_pause;
    char     mot_de_passe[MOT_DE_PASSE_MAX + 1];
    char     message[96];
    Couleur  couleur_message;
    long     message_fin;                   /* instant réel de disparition  */
} Etat;

/*
 * Affiche un message sous le plateau pendant MESSAGE_MS.
 *   IN/OUT e       : état du jeu
 *   IN     couleur : couleur du message
 *   IN     texte   : message
 */
static void definir_message(Etat *e, Couleur couleur, const char *texte)
{
    snprintf(e->message, sizeof e->message, "%s", texte);
    e->couleur_message = couleur;
    e->message_fin = term_millis() + MESSAGE_MS;
}

/*
 * Redessine tout l'écran de jeu.
 *   IN  e : état du jeu
 */
static void dessiner(const Etat *e)
{
    Hud hud;

    hud.total = e->total;
    hud.vies = e->partie->vies;
    hud.score = e->partie->score;
    hud.en_pause = e->en_pause;
    hud.mot_de_passe = e->mot_de_passe;
    hud.message = e->message;
    hud.couleur_message = e->couleur_message;
    afficher_plateau(e->niveau, &hud);
}

/*
 * Convertit un déplacement (dx, dy) en Direction, et inversement.
 */
static Direction vers_direction(int dx, int dy)
{
    if (dy < 0) return DIR_HAUT;
    if (dy > 0) return DIR_BAS;
    if (dx < 0) return DIR_GAUCHE;
    return DIR_DROITE;
}

static void depuis_direction(Direction d, int *dx, int *dy)
{
    *dx = (d == DIR_GAUCHE) ? -1 : (d == DIR_DROITE) ? 1 : 0;
    *dy = (d == DIR_HAUT) ? -1 : (d == DIR_BAS) ? 1 : 0;
}

/*
 * Une case peut-elle recevoir un bloc poussé ou lancé ? Il faut qu'elle soit
 * dans le plateau, vide, et que le héros n'y soit pas. (La balle traverse
 * tout : elle n'empêche rien.)
 *   IN  n    : niveau
 *   IN  x, y : case visée
 *   Renvoie 1 si oui, 0 sinon.
 */
static int case_libre_pour_bloc(const Niveau *n, int x, int y)
{
    return niveau_dans_plateau(x, y)
        && n->cases[y][x] == CASE_VIDE
        && !(n->heros.x == x && n->heros.y == y);
}

/*
 * Déplace le contenu d'une case (bloc et son état) vers une case vide.
 *   IN/OUT n          : niveau
 *   IN     x0, y0     : case de départ
 *   IN     x1, y1     : case d'arrivée
 */
static void deplacer_contenu(Niveau *n, int x0, int y0, int x1, int y1)
{
    n->cases[y1][x1] = n->cases[y0][x0];
    n->deja_pousse[y1][x1] = n->deja_pousse[y0][x0];
    n->fleche[y1][x1] = n->fleche[y0][x0];
    n->glisse[y1][x1] = n->glisse[y0][x0];
    n->cases[y0][x0] = CASE_VIDE;
    n->deja_pousse[y0][x0] = 0;
    n->fleche[y0][x0] = DIR_AUCUNE;
    n->glisse[y0][x0] = 0;
}

/*
 * Pousse le bloc situé en (x, y) dans la direction (dx, dy). Un bloc ne peut
 * être poussé qu'une seule fois, et jamais hors du plateau. Un bloc flèche
 * continue ensuite à glisser tout seul (voir avancer_fleches).
 *   IN/OUT n      : niveau
 *   IN     x, y   : position du bloc
 *   IN     dx, dy : direction de la poussée
 *   Renvoie 1 si le bloc a bougé, 0 sinon.
 */
static int pousser_bloc(Niveau *n, int x, int y, int dx, int dy)
{
    if (n->deja_pousse[y][x] || !case_libre_pour_bloc(n, x + dx, y + dy)) {
        return 0;
    }
    deplacer_contenu(n, x, y, x + dx, y + dy);
    n->deja_pousse[y + dy][x + dx] = 1;
    if (n->cases[y + dy][x + dx] == CASE_FLECHE) {
        n->fleche[y + dy][x + dx] = (char)vers_direction(dx, dy);
        n->glisse[y + dy][x + dx] = 1;
    }
    return 1;
}

/*
 * Tente de déplacer le héros d'une case.
 *   IN/OUT n      : niveau
 *   IN     dx, dy : direction (une seule case, jamais en diagonale)
 *   Renvoie DEP_RIEN, DEP_BOUGE ou DEP_MORT.
 */
static ResultatDeplacement deplacer_heros(Niveau *n, int dx, int dy)
{
    int x = n->heros.x + dx;
    int y = n->heros.y + dy;

    n->regard_dx = dx;                  /* sert à viser le bloc à casser */
    n->regard_dy = dy;
    if (!niveau_dans_plateau(x, y)) {
        return DEP_RIEN;                /* on ne sort pas du niveau */
    }
    switch (n->cases[y][x]) {
    case CASE_VIDE:
        break;
    case CASE_OISEAU:
        n->cases[y][x] = CASE_VIDE;     /* oiseau récupéré */
        n->oiseaux_restants--;
        break;
    case CASE_PIEGE:
        n->heros.x = x;                 /* on montre le héros sur le piège */
        n->heros.y = y;
        return DEP_MORT;
    case CASE_CLIGNOTANT:
        if (n->clignotants_visibles) {
            return DEP_RIEN;
        }
        break;
    case CASE_POUSSABLE:
    case CASE_FLECHE:
        if (!pousser_bloc(n, x, y, dx, dy)) {
            return DEP_RIEN;
        }
        break;
    default:                            /* bloc cassable ou invincible */
        return DEP_RIEN;
    }
    n->heros.x = x;
    n->heros.y = y;
    return DEP_BOUGE;
}

/*
 * Casse le bloc cassable situé devant le héros (dans la dernière direction
 * demandée). Le bloc ne libère aucun objet.
 *   IN/OUT n : niveau
 *   Renvoie 1 si un bloc a été cassé, 0 sinon.
 */
static int casser_bloc(Niveau *n)
{
    int x = n->heros.x + n->regard_dx;
    int y = n->heros.y + n->regard_dy;

    if (niveau_dans_plateau(x, y) && n->cases[y][x] == CASE_CASSABLE) {
        n->cases[y][x] = CASE_VIDE;
        return 1;
    }
    return 0;
}

/*
 * Fait avancer chaque balle d'une case en diagonale. Une balle rebondit
 * uniquement sur les bords du plateau et traverse tous les blocs.
 *   IN/OUT n : niveau
 */
static void avancer_balles(Niveau *n)
{
    int i;

    for (i = 0; i < n->nb_balles; i++) {
        Balle *b = &n->balles[i];

        if (!niveau_dans_plateau(b->pos.x + b->dx, b->pos.y)) {
            b->dx = -b->dx;             /* rebond sur un bord vertical   */
        }
        if (!niveau_dans_plateau(b->pos.x, b->pos.y + b->dy)) {
            b->dy = -b->dy;             /* rebond sur un bord horizontal */
        }
        b->pos.x += b->dx;
        b->pos.y += b->dy;
    }
}

/*
 * Fait glisser d'une case chaque bloc flèche lancé ; il s'arrête devant le
 * premier obstacle (bloc, oiseau, héros ou bord du plateau).
 *   IN/OUT n : niveau
 *   Renvoie 1 si un bloc a bougé ou s'est arrêté.
 */
static int avancer_fleches(Niveau *n)
{
    Position lances[LIGNES * COLONNES];
    int nb = 0, i, x, y, change = 0;

    /* on relève d'abord les blocs lancés, pour ne pas déplacer deux fois
     * le même bloc dans un seul tour */
    for (y = 0; y < LIGNES; y++) {
        for (x = 0; x < COLONNES; x++) {
            if (n->glisse[y][x]) {
                lances[nb].x = x;
                lances[nb].y = y;
                nb++;
            }
        }
    }
    for (i = 0; i < nb; i++) {
        int dx, dy;

        x = lances[i].x;
        y = lances[i].y;
        depuis_direction((Direction)n->fleche[y][x], &dx, &dy);
        if (case_libre_pour_bloc(n, x + dx, y + dy)) {
            deplacer_contenu(n, x, y, x + dx, y + dy);
        } else {
            n->glisse[y][x] = 0;        /* arrêté par un obstacle */
        }
        change = 1;
    }
    return change;
}

/*
 * Exécute les actions dont la minuterie est échue (balle, blocs flèches,
 * blocs clignotants), d'après l'horloge du niveau.
 *   IN/OUT n : niveau
 *   Renvoie 1 si quelque chose a bougé (il faut redessiner).
 */
static int mettre_a_jour(Niveau *n)
{
    int change = 0;

    if (n->nb_balles > 0 && n->temps_ms >= n->prochaine_balle_ms) {
        avancer_balles(n);
        n->prochaine_balle_ms += BALLE_MS;
        if (n->prochaine_balle_ms <= n->temps_ms) {     /* gros retard */
            n->prochaine_balle_ms = n->temps_ms + BALLE_MS;
        }
        change = 1;
    }
    if (n->temps_ms >= n->prochaine_fleche_ms) {
        change |= avancer_fleches(n);
        n->prochaine_fleche_ms = n->temps_ms + FLECHE_MS;
    }
    if (n->temps_ms >= n->prochain_clignotement_ms) {
        n->clignotants_visibles = !n->clignotants_visibles;
        n->prochain_clignotement_ms = n->temps_ms + CLIGNOTEMENT_MS;
        change = 1;
    }
    return change;
}

/*
 * Indique si une balle est sur la case du héros.
 *   IN  n : niveau
 *   Renvoie 1 si le héros est touché.
 */
static int touche_par_balle(const Niveau *n)
{
    int i;

    for (i = 0; i < n->nb_balles; i++) {
        if (n->balles[i].pos.x == n->heros.x
            && n->balles[i].pos.y == n->heros.y) {
            return 1;
        }
    }
    return 0;
}

/*
 * Le héros perd une vie : on montre ce qui s'est passé, puis le niveau
 * recommence depuis son fichier (chronomètre remis à 120 s).
 *   IN/OUT e      : état du jeu
 *   IN     raison : explication affichée ("Touché par la balle !", ...)
 *   Renvoie 1 si le joueur n'a plus de vie (Game Over), 0 sinon.
 */
static int perdre_une_vie(Etat *e, const char *raison)
{
    char texte[96];
    char erreur[200];

    e->partie->vies--;
    snprintf(texte, sizeof texte, "%s  Vies restantes : %d", raison,
             e->partie->vies > 0 ? e->partie->vies : 0);
    definir_message(e, COULEUR_ROUGE, texte);
    e->en_pause = 0;
    dessiner(e);
    term_pause_ms(1200);
    term_vider_touches();               /* les touches tapées trop tard sont oubliées */
    if (e->partie->vies <= 0) {
        return 1;
    }
    if (!niveau_charger(e->niveau, e->niveau->numero, erreur, sizeof erreur)) {
        return 1;                       /* fichier disparu entre-temps */
    }
    definir_message(e, COULEUR_JAUNE, "Le niveau recommence. Bonne chance !");
    return 0;
}

/*
 * Traduit une touche fléchée en déplacement.
 *   IN  touche : touche lue
 *   OUT dx, dy : déplacement correspondant
 *   Renvoie 1 si c'est une flèche, 0 sinon.
 */
static int direction_touche(int touche, int *dx, int *dy)
{
    *dx = 0;
    *dy = 0;
    switch (touche) {
    case TOUCHE_HAUT:   *dy = -1; return 1;
    case TOUCHE_BAS:    *dy = 1;  return 1;
    case TOUCHE_GAUCHE: *dx = -1; return 1;
    case TOUCHE_DROITE: *dx = 1;  return 1;
    default:            return 0;
    }
}

FinNiveau jeu_jouer_niveau(Niveau *n, int total, Partie *partie, Bilan *bilan)
{
    Etat e;
    long dernier_instant;
    long seconde_affichee = -1;
    int redessiner = 1;

    memset(&e, 0, sizeof e);
    e.niveau = n;
    e.partie = partie;
    e.total = total;
    niveau_mot_de_passe(n->numero, e.mot_de_passe, sizeof e.mot_de_passe);

    term_effacer();
    term_vider_touches();
    definir_message(&e, COULEUR_CYAN, n->temps_ms == 0
                    ? "Récupérez les 4 oiseaux sans vous faire toucher !"
                    : "Partie reprise. Bonne chance !");
    dernier_instant = term_millis();

    for (;;) {
        long maintenant = term_millis();
        long dt = maintenant - dernier_instant;
        int touche;
        int mort = 0;
        const char *raison = "";

        dernier_instant = maintenant;
        if (dt < 0) {
            dt = 0;
        } else if (dt > DT_MAX_MS) {
            dt = DT_MAX_MS;             /* après un blocage, pas de "saut" */
        }

        /* --- 1. touches --- */
        while (!mort && (touche = term_lire_touche()) != TOUCHE_AUCUNE) {
            int dx, dy;

            if (touche == TOUCHE_ECHAP) {
                return FIN_ABANDON;
            }
            if (touche == 's') {
                return FIN_SAUVEGARDE;
            }
            if (touche == 'p') {
                e.en_pause = !e.en_pause;
                redessiner = 1;
                continue;
            }
            if (touche == 'r') {
                mort = 1;
                raison = "Niveau recommencé.";
                break;
            }
            if (e.en_pause) {
                continue;               /* pendant la pause, rien ne bouge */
            }
            if (touche == 'c' || touche == ' ') {
                if (casser_bloc(n)) {
                    redessiner = 1;
                }
                continue;
            }
            if (!direction_touche(touche, &dx, &dy)) {
                continue;
            }
            switch (deplacer_heros(n, dx, dy)) {
            case DEP_MORT:
                mort = 1;
                raison = "Bloc piégé !";
                break;
            case DEP_BOUGE:
                redessiner = 1;
                if (touche_par_balle(n)) {
                    mort = 1;
                    raison = "Touché par la balle !";
                }
                break;
            default:
                break;
            }
        }

        /* --- 2. horloge, balle, blocs --- */
        if (!mort && !e.en_pause) {
            n->temps_ms += dt;
            if (mettre_a_jour(n)) {
                redessiner = 1;
            }
            if (touche_par_balle(n)) {
                mort = 1;
                raison = "Touché par la balle !";
            } else if (n->temps_ms >= TEMPS_NIVEAU_MS) {
                n->temps_ms = TEMPS_NIVEAU_MS;
                mort = 1;
                raison = "Temps écoulé !";
            }
        }

        /* --- 3. victoire ou vie perdue --- */
        if (!mort && n->oiseaux_restants == 0) {
            bilan->temps_restant_ms = TEMPS_NIVEAU_MS - n->temps_ms;
            bilan->points = (int)(bilan->temps_restant_ms / 1000)
                          * POINTS_PAR_SECONDE;
            partie->score += bilan->points;
            definir_message(&e, COULEUR_VERT, "Les 4 oiseaux sont sauvés !");
            dessiner(&e);
            term_pause_ms(1000);
            term_vider_touches();
            return FIN_GAGNE;
        }
        if (mort) {
            if (perdre_une_vie(&e, raison)) {
                return FIN_PERDU;
            }
            dernier_instant = term_millis();
            seconde_affichee = -1;
            redessiner = 1;
        }

        /* --- 4. affichage, seulement si nécessaire --- */
        if (e.message[0] != '\0' && term_millis() >= e.message_fin) {
            e.message[0] = '\0';
            redessiner = 1;
        }
        if (n->temps_ms / 1000 != seconde_affichee) {       /* chronomètre */
            seconde_affichee = n->temps_ms / 1000;
            redessiner = 1;
        }
        if (redessiner) {
            dessiner(&e);
            redessiner = 0;
        }

        /* --- 5. on rend la main au système --- */
        term_pause_ms(TICK_MS);
    }
}
