#include "jeu.h"

#include <stdio.h>
#include <string.h>

#include "affichage.h"
#include "config.h"
#include "terminal.h"

#define TICK_MS     15
#define DT_MAX_MS   100
#define MESSAGE_MS  2500

typedef enum {
    DEP_RIEN,
    DEP_BOUGE,
    DEP_MORT
} ResultatDeplacement;

typedef struct {
    Niveau  *niveau;
    Partie  *partie;
    int      total;
    int      en_pause;
    char     mot_de_passe[MOT_DE_PASSE_MAX + 1];
    char     message[96];
    Couleur  couleur_message;
    long     message_fin;
} Etat;

static void definir_message(Etat *e, Couleur couleur, const char *texte)
{
    snprintf(e->message, sizeof e->message, "%s", texte);
    e->couleur_message = couleur;
    e->message_fin = term_millis() + MESSAGE_MS;
}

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

static int case_libre_pour_bloc(const Niveau *n, int x, int y)
{
    return niveau_dans_plateau(x, y)
        && n->cases[y][x] == CASE_VIDE
        && !(n->heros.x == x && n->heros.y == y);
}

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

static ResultatDeplacement deplacer_heros(Niveau *n, int dx, int dy)
{
    int x = n->heros.x + dx;
    int y = n->heros.y + dy;

    n->regard_dx = dx;
    n->regard_dy = dy;
    if (!niveau_dans_plateau(x, y)) {
        return DEP_RIEN;
    }
    switch (n->cases[y][x]) {
    case CASE_VIDE:
        break;
    case CASE_OISEAU:
        n->cases[y][x] = CASE_VIDE;
        n->oiseaux_restants--;
        break;
    case CASE_PIEGE:
        n->heros.x = x;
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
    default:
        return DEP_RIEN;
    }
    n->heros.x = x;
    n->heros.y = y;
    return DEP_BOUGE;
}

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

static void avancer_balles(Niveau *n)
{
    int i;

    for (i = 0; i < n->nb_balles; i++) {
        Balle *b = &n->balles[i];

        if (!niveau_dans_plateau(b->pos.x + b->dx, b->pos.y)) {
            b->dx = -b->dx;
        }
        if (!niveau_dans_plateau(b->pos.x, b->pos.y + b->dy)) {
            b->dy = -b->dy;
        }
        b->pos.x += b->dx;
        b->pos.y += b->dy;
    }
}

static int avancer_fleches(Niveau *n)
{
    Position lances[LIGNES * COLONNES];
    int nb = 0, i, x, y, change = 0;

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
            n->glisse[y][x] = 0;
        }
        change = 1;
    }
    return change;
}

static int mettre_a_jour(Niveau *n)
{
    int change = 0;

    if (n->nb_balles > 0 && n->temps_ms >= n->prochaine_balle_ms) {
        avancer_balles(n);
        n->prochaine_balle_ms += BALLE_MS;
        if (n->prochaine_balle_ms <= n->temps_ms) {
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
    term_vider_touches();
    if (e->partie->vies <= 0) {
        return 1;
    }
    if (!niveau_charger(e->niveau, e->niveau->numero, erreur, sizeof erreur)) {
        return 1;
    }
    definir_message(e, COULEUR_JAUNE, "Le niveau recommence. Bonne chance !");
    return 0;
}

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
            dt = DT_MAX_MS;
        }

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
                continue;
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

        if (e.message[0] != '\0' && term_millis() >= e.message_fin) {
            e.message[0] = '\0';
            redessiner = 1;
        }
        if (n->temps_ms / 1000 != seconde_affichee) {
            seconde_affichee = n->temps_ms / 1000;
            redessiner = 1;
        }
        if (redessiner) {
            dessiner(&e);
            redessiner = 0;
        }

        term_pause_ms(TICK_MS);
    }
}
