/*
 * affichage.c - Dessin du plateau et des écrans (interface violette).
 *
 * L'interface est conçue pour un terminal de 80 x 24 : une barre de titre,
 * des panneaux encadrés, un logo en dégradé de violet et des menus que l'on
 * parcourt avec les flèches. Elle n'utilise que des codes couleur ANSI et des
 * caractères Unicode présents dans les polices de console.
 *
 * Optimisations d'affichage :
 *   - l'image est redessinée "sur place" (curseur ramené en haut à gauche),
 *     jamais en effaçant tout l'écran : pas de scintillement ;
 *   - stdout est entièrement tamponné : une image = un seul appel système ;
 *   - un code couleur n'est émis que lorsque la couleur change réellement.
 */
#include "affichage.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "config.h"

#define MARGE            "  "   /* marge à gauche de chaque ligne            */
#define LARGEUR_ECRAN    76     /* colonnes utiles (terminal de 80)          */
#define ECART            2      /* espace entre deux panneaux côte à côte    */
#define LARGEUR_PANNEAU  28     /* panneau d'état à droite du plateau        */
#define UNITES_TEMPS     ((int)(TEMPS_NIVEAU_MS / UNITE_TEMPS_MS))  /* 60   */

/* Raccourci : séquence de la couleur COULEUR_x */
#define C(x) term_couleur(COULEUR_##x)

/* ======================================================================== */
/* Outils sur les chaînes UTF-8 / ANSI                                       */
/* ======================================================================== */

/*
 * Nombre de colonnes occupées à l'écran par une chaîne : les séquences ANSI
 * ne comptent pas, et un caractère UTF-8 (plusieurs octets) compte pour un.
 *   IN  s : chaîne
 *   Renvoie la largeur affichée.
 */
static int largeur_visible(const char *s)
{
    int n = 0;

    while (*s != '\0') {
        if (*s == '\033') {             /* séquence ESC [ ... lettre */
            s++;
            if (*s == '[') {
                s++;
            }
            while (*s != '\0' && !(*s >= '@' && *s <= '~')) {
                s++;
            }
            if (*s != '\0') {
                s++;
            }
            continue;
        }
        if (((unsigned char)*s & 0xC0) != 0x80) {   /* pas un octet de suite */
            n++;
        }
        s++;
    }
    return n;
}

/*
 * Ajoute une chaîne à la fin d'un tampon, sans jamais déborder.
 *   IN/OUT dest   : tampon
 *   IN     taille : taille du tampon
 *   IN     s      : chaîne à ajouter
 */
static void ajouter(char *dest, size_t taille, const char *s)
{
    size_t l = strlen(dest);

    if (l + 1 < taille) {
        snprintf(dest + l, taille - l, "%s", s);
    }
}

/* Ajoute `n` fois la chaîne `s` (même paramètres que ajouter). */
static void ajouter_repete(char *dest, size_t taille, const char *s, int n)
{
    while (n-- > 0) {
        ajouter(dest, taille, s);
    }
}

/* Ajoute `s` puis des espaces pour occuper exactement `largeur` colonnes. */
static void ajouter_cale(char *dest, size_t taille, const char *s, int largeur)
{
    ajouter(dest, taille, s);
    ajouter_repete(dest, taille, " ", largeur - largeur_visible(s));
}

/* Affiche `n` espaces. */
static void espaces(int n)
{
    while (n-- > 0) {
        putchar(' ');
    }
}

/*
 * N'envoie le code couleur au terminal que si la couleur change.
 *   IN/OUT courante : couleur actuellement active
 *   IN     voulue   : couleur souhaitée
 */
static void choisir_couleur(Couleur *courante, Couleur voulue)
{
    if (*courante != voulue) {
        printf("%s", term_couleur(voulue));
        *courante = voulue;
    }
}

/* ======================================================================== */
/* Lignes simples                                                            */
/* ======================================================================== */

static void ligne_vide(void)
{
    term_fin_ligne();
}

/* Ligne de texte dans la couleur du thème, façon printf. */
static void ligne(const char *format, ...)
{
    va_list arguments;

    printf(MARGE "%s", C(TEXTE));
    va_start(arguments, format);
    vprintf(format, arguments);
    va_end(arguments);
    printf("%s", C(NORMAL));
    term_fin_ligne();
}

/* Ligne centrée dans la largeur de l'écran. */
static void ligne_centree(Couleur couleur, const char *texte)
{
    printf(MARGE);
    espaces((LARGEUR_ECRAN - largeur_visible(texte)) / 2);
    printf("%s%s%s", term_couleur(couleur), texte, C(NORMAL));
    term_fin_ligne();
}

/*
 * Barre de titre pleine largeur : "♫ PLUMES │ section ......... droite".
 *   IN  section : partie gauche après le nom du jeu
 *   IN  droite  : texte aligné à droite ("" si aucun)
 */
static void barre_titre(const char *section, const char *droite)
{
    char gauche[64], milieu[160], fin[64];
    int vide;

    snprintf(gauche, sizeof gauche, " %s PLUMES ", SYMBOLE_OISEAU);
    snprintf(milieu, sizeof milieu, "%s%s", section[0] ? "│ " : "", section);
    snprintf(fin, sizeof fin, "%s ", droite);
    vide = LARGEUR_ECRAN - largeur_visible(gauche) - largeur_visible(milieu)
         - largeur_visible(fin);

    printf(MARGE "%s%s%s%s", C(BARRE), gauche, C(BARRE_DOUX), milieu);
    espaces(vide);
    printf("%s%s%s", C(BARRE), fin, C(NORMAL));
    term_fin_ligne();
}

/*
 * Ligne d'aide : touches présentées comme des touches de clavier.
 *   IN  paires    : { touche, action, touche, action, ... }
 *   IN  nb_paires : nombre de couples touche / action
 */
static void ligne_aide(const char *const paires[], int nb_paires)
{
    int i;

    printf(MARGE);
    for (i = 0; i < nb_paires; i++) {
        printf("%s %s %s %s%s", C(TOUCHE), paires[2 * i], C(DISCRET),
               paires[2 * i + 1], i + 1 < nb_paires ? "   " : "");
    }
    printf("%s", C(NORMAL));
    term_fin_ligne();
}

/* "[une touche] action" précédé d'une ligne vide. */
static void invite_touche(const char *action)
{
    const char *const aide[] = { "une touche", action };

    ligne_vide();
    ligne_aide(aide, 1);
}

/* ======================================================================== */
/* Panneaux encadrés                                                         */
/* ======================================================================== */
/* Un panneau est préparé ligne par ligne en mémoire, puis affiché. Cela
 * permet de poser deux panneaux côte à côte, ou un panneau à droite du
 * plateau, sans calcul de positionnement compliqué. */

#define PANNEAU_LIGNES  24
#define PANNEAU_OCTETS  768

typedef struct {
    int  largeur;                       /* bordures comprises */
    int  nb;                            /* lignes déjà écrites */
    char l[PANNEAU_LIGNES][PANNEAU_OCTETS];
} Panneau;

/* Réserve une nouvelle ligne (vide) dans le panneau et la renvoie. */
static char *panneau_nouvelle_ligne(Panneau *p)
{
    char *l;

    if (p->nb >= PANNEAU_LIGNES) {
        p->nb = PANNEAU_LIGNES - 1;     /* sécurité : jamais de débordement */
    }
    l = p->l[p->nb++];
    l[0] = '\0';
    return l;
}

/*
 * Bordure horizontale, avec un titre éventuel : ╭─ TITRE ──────╮
 *   IN/OUT p              : panneau
 *   IN     gauche, droite : caractères des coins
 *   IN     titre          : titre, ou NULL
 */
static void panneau_bordure(Panneau *p, const char *gauche, const char *droite,
                            const char *titre)
{
    char *l = panneau_nouvelle_ligne(p);
    int reste = p->largeur - 2;

    ajouter(l, PANNEAU_OCTETS, C(CADRE));
    ajouter(l, PANNEAU_OCTETS, gauche);
    if (titre != NULL && titre[0] != '\0') {
        ajouter(l, PANNEAU_OCTETS, "─ ");
        ajouter(l, PANNEAU_OCTETS, C(ACCENT));
        ajouter(l, PANNEAU_OCTETS, titre);
        ajouter(l, PANNEAU_OCTETS, C(CADRE));
        ajouter(l, PANNEAU_OCTETS, " ");
        reste -= largeur_visible(titre) + 3;
    }
    ajouter_repete(l, PANNEAU_OCTETS, "─", reste);
    ajouter(l, PANNEAU_OCTETS, droite);
    ajouter(l, PANNEAU_OCTETS, C(NORMAL));
}

/* Commence un panneau de `largeur` colonnes avec un titre. */
static void panneau_debut(Panneau *p, int largeur, const char *titre)
{
    p->largeur = largeur;
    p->nb = 0;
    panneau_bordure(p, "╭", "╮", titre);
}

/* Ligne de séparation à l'intérieur du panneau. */
static void panneau_separateur(Panneau *p, const char *titre)
{
    panneau_bordure(p, "├", "┤", titre);
}

/* Termine le panneau. */
static void panneau_fin(Panneau *p)
{
    panneau_bordure(p, "╰", "╯", NULL);
}

/*
 * Ligne de contenu : │ texte │, complétée par des espaces.
 *   IN/OUT p     : panneau
 *   IN     style : couleur par défaut du texte ; si le style a un fond
 *                  (ligne sélectionnée d'un menu), toute la ligne est colorée
 *   IN     texte : contenu (peut contenir des codes couleur)
 */
static void panneau_contenu(Panneau *p, Couleur style, const char *texte)
{
    char *l = panneau_nouvelle_ligne(p);
    int vide = p->largeur - 4 - largeur_visible(texte);

    ajouter(l, PANNEAU_OCTETS, C(CADRE));
    ajouter(l, PANNEAU_OCTETS, "│");
    ajouter(l, PANNEAU_OCTETS, term_couleur(style));
    ajouter(l, PANNEAU_OCTETS, " ");
    ajouter(l, PANNEAU_OCTETS, texte);
    ajouter(l, PANNEAU_OCTETS, term_couleur(style));
    ajouter_repete(l, PANNEAU_OCTETS, " ", vide + 1);
    ajouter(l, PANNEAU_OCTETS, C(CADRE));
    ajouter(l, PANNEAU_OCTETS, "│");
    ajouter(l, PANNEAU_OCTETS, C(NORMAL));
}

/* Ligne de contenu façon printf, dans la couleur de texte du thème. */
static void panneau_texte(Panneau *p, const char *format, ...)
{
    char texte[PANNEAU_OCTETS];
    va_list arguments;

    va_start(arguments, format);
    vsnprintf(texte, sizeof texte, format, arguments);
    va_end(arguments);
    panneau_contenu(p, COULEUR_TEXTE, texte);
}

/* Ligne "étiquette ........ valeur" : valeur alignée à droite. */
static void panneau_gauche_droite(Panneau *p, const char *gauche,
                                  const char *droite)
{
    char texte[PANNEAU_OCTETS] = "";
    int interieur = p->largeur - 4;

    ajouter(texte, sizeof texte, gauche);
    ajouter_repete(texte, sizeof texte, " ",
                   interieur - largeur_visible(gauche) - largeur_visible(droite));
    ajouter(texte, sizeof texte, droite);
    panneau_contenu(p, COULEUR_TEXTE, texte);
}

/* Ajoute des lignes vides jusqu'à avoir `nb` lignes (bordure du haut
 * comprise) : pour que deux panneaux voisins aient la même hauteur. */
static void panneau_completer(Panneau *p, int nb)
{
    while (p->nb < nb && p->nb < PANNEAU_LIGNES - 1) {
        panneau_contenu(p, COULEUR_TEXTE, "");
    }
}

/*
 * Affiche un panneau, ou deux côte à côte.
 *   IN  gauche  : premier panneau
 *   IN  droite  : second panneau, ou NULL
 *   IN  retrait : décalage vers la droite, en colonnes
 */
static void afficher_panneaux(const Panneau *gauche, const Panneau *droite,
                              int retrait)
{
    int nb = gauche->nb;
    int i;

    if (droite != NULL && droite->nb > nb) {
        nb = droite->nb;
    }
    for (i = 0; i < nb; i++) {
        printf(MARGE);
        espaces(retrait);
        if (i < gauche->nb) {
            printf("%s", gauche->l[i]);
        } else {
            espaces(gauche->largeur);
        }
        if (droite != NULL && i < droite->nb) {
            espaces(ECART);
            printf("%s", droite->l[i]);
        }
        term_fin_ligne();
    }
}

/*
 * Ajoute une barre de progression ████░░░░ à un tampon.
 *   IN/OUT dest    : tampon
 *   IN     taille  : taille du tampon
 *   IN     valeur  : valeur actuelle
 *   IN     max     : valeur correspondant à une barre pleine
 *   IN     largeur : largeur de la barre en colonnes
 */
static void barre_progression(char *dest, size_t taille, long valeur, long max,
                              int largeur)
{
    int plein = (max > 0) ? (int)(valeur * largeur / max) : 0;

    if (plein < 0) {
        plein = 0;
    } else if (plein > largeur) {
        plein = largeur;
    }
    ajouter(dest, taille, C(ACCENT));
    ajouter_repete(dest, taille, "█", plein);
    ajouter(dest, taille, C(SOL));
    ajouter_repete(dest, taille, "░", largeur - plein);
    ajouter(dest, taille, C(TEXTE));
}

/*
 * Ajoute des cœurs à un tampon : pleins pour les vies restantes, éteints
 * pour les vies perdues.
 *   IN/OUT dest   : tampon
 *   IN     taille : taille du tampon
 *   IN     vies   : vies restantes
 */
static void coeurs(char *dest, size_t taille, int vies)
{
    int i;

    for (i = 0; (i < VIES_DEPART || i < vies) && i < 10; i++) {
        ajouter(dest, taille, i < vies ? C(ROUGE) : C(GRIS));
        ajouter(dest, taille, SYMBOLE_VIE);
        if (i + 1 < VIES_DEPART || i + 1 < vies) {
            ajouter(dest, taille, " ");
        }
    }
    ajouter(dest, taille, C(TEXTE));
}

/*
 * Écrit une durée sous la forme mm:ss (secondes arrondies au-dessus).
 *   OUT dest   : texte
 *   IN  taille : taille du tampon
 *   IN  ms     : durée en millisecondes
 */
static void format_temps(char *dest, size_t taille, long ms)
{
    long s = (ms + 999) / 1000;

    if (s < 0) {
        s = 0;
    }
    snprintf(dest, taille, "%02ld:%02ld", s / 60, s % 60);
}

/* ======================================================================== */
/* Écran de jeu                                                              */
/* ======================================================================== */

/*
 * Apparence d'une case du plateau. Ce qui est "au-dessus" l'emporte : la
 * balle (qui traverse tout), puis le héros, puis le contenu de la case.
 *   IN  n       : niveau
 *   IN  x, y    : case
 *   OUT couleur : couleur à utiliser
 *   Renvoie la chaîne de 2 colonnes à afficher.
 */
static const char *aspect_case(const Niveau *n, int x, int y, Couleur *couleur)
{
    int i;

    for (i = 0; i < n->nb_balles; i++) {
        if (n->balles[i].pos.x == x && n->balles[i].pos.y == y) {
            *couleur = COULEUR_MAGENTA;
            return AFF_BALLE;
        }
    }
    if (n->heros.x == x && n->heros.y == y) {
        *couleur = COULEUR_VERT;
        return AFF_HEROS;
    }
    switch (n->cases[y][x]) {
    case CASE_OISEAU:
        *couleur = COULEUR_JAUNE;
        return AFF_OISEAU;
    case CASE_CASSABLE:
        *couleur = COULEUR_ORANGE;
        return AFF_CASSABLE;
    case CASE_PIEGE:
        *couleur = COULEUR_ROUGE;
        return AFF_PIEGE;
    case CASE_INVINCIBLE:
        *couleur = COULEUR_MUR;
        return AFF_INVINCIBLE;
    case CASE_CLIGNOTANT:
        *couleur = n->clignotants_visibles ? COULEUR_BLEU : COULEUR_PIEGE_OFF;
        return n->clignotants_visibles ? AFF_CLIGNOTANT : AFF_CLIGNOTANT_ABSENT;
    case CASE_POUSSABLE:
        /* un bloc déjà poussé ne bougera plus : il est grisé */
        *couleur = n->deja_pousse[y][x] ? COULEUR_DISCRET : COULEUR_ACCENT;
        return AFF_POUSSABLE;
    case CASE_FLECHE:
        *couleur = COULEUR_CYAN;
        switch (n->fleche[y][x]) {
        case DIR_HAUT:   return AFF_FLECHE_HAUT;
        case DIR_BAS:    return AFF_FLECHE_BAS;
        case DIR_GAUCHE: return AFF_FLECHE_GAUCHE;
        case DIR_DROITE: return AFF_FLECHE_DROITE;
        default:         return AFF_FLECHE_NEUVE;
        }
    default:
        *couleur = COULEUR_SOL;
        return AFF_VIDE;
    }
}

/*
 * Couleur d'une case du cadre-chronomètre. Les UNITES_TEMPS cases du cadre
 * sont numérotées dans le sens des aiguilles d'une montre à partir du coin
 * haut gauche ; chaque case représente UNITE_TEMPS_MS (2 s). Les cases
 * écoulées s'éteignent ; quand il en reste 10 ou moins, elles passent au rouge.
 *   IN  numero  : numéro de la case du cadre (0 à UNITES_TEMPS - 1)
 *   IN  ecoules : nombre de cases déjà écoulées
 *   Renvoie la couleur de la case.
 */
static Couleur couleur_unite(int numero, int ecoules)
{
    if (numero < ecoules) {
        return COULEUR_SOL;
    }
    return (UNITES_TEMPS - ecoules <= 10) ? COULEUR_ROUGE : COULEUR_DEGRADE_3;
}

/*
 * Prépare le panneau d'état affiché à droite du plateau.
 *   OUT p   : panneau rempli
 *   IN  n   : niveau en cours
 *   IN  hud : informations de partie
 */
static void construire_panneau(Panneau *p, const Niveau *n, const Hud *hud)
{
    char texte[PANNEAU_OCTETS], valeur[64];
    long restant = TEMPS_NIVEAU_MS - n->temps_ms;
    int sauves = OISEAUX_PAR_NIVEAU - n->oiseaux_restants;
    int i;

    panneau_debut(p, LARGEUR_PANNEAU, "PARTIE");

    texte[0] = '\0';
    coeurs(texte, sizeof texte, hud->vies);
    panneau_gauche_droite(p, "Vies", texte);

    snprintf(texte, sizeof texte, "%s%d", C(JAUNE), hud->score);
    panneau_gauche_droite(p, "Score", texte);

    format_temps(valeur, sizeof valeur, restant);
    snprintf(texte, sizeof texte, "%s%s",
             restant <= 20000 ? C(ROUGE) : C(TEXTE), valeur);
    panneau_gauche_droite(p, "Temps", texte);

    /* oiseaux : jaunes quand ils sont sauvés */
    texte[0] = '\0';
    for (i = 0; i < OISEAUX_PAR_NIVEAU; i++) {
        ajouter(texte, sizeof texte, i < sauves ? C(JAUNE) : C(SOL));
        ajouter(texte, sizeof texte, SYMBOLE_OISEAU);
    }
    snprintf(valeur, sizeof valeur, " %s%d/%d", C(TEXTE), sauves,
             OISEAUX_PAR_NIVEAU);
    ajouter(texte, sizeof texte, valeur);
    panneau_gauche_droite(p, "Oiseaux", texte);

    /* progression dans la partie : un carré par niveau */
    texte[0] = '\0';
    if (hud->total <= 10) {
        for (i = 1; i <= hud->total; i++) {
            ajouter(texte, sizeof texte,
                    i < n->numero ? C(ACCENT)
                    : i == n->numero ? C(JAUNE) : C(SOL));
            ajouter(texte, sizeof texte, "■");
        }
        ajouter(texte, sizeof texte, " ");
    }
    snprintf(valeur, sizeof valeur, "%s%d/%d", C(TEXTE), n->numero, hud->total);
    ajouter(texte, sizeof texte, valeur);
    panneau_gauche_droite(p, "Niveau", texte);

    snprintf(texte, sizeof texte, "%s%s", C(ACCENT),
             hud->mot_de_passe[0] ? hud->mot_de_passe : "-");
    panneau_gauche_droite(p, "Code", texte);

    panneau_separateur(p, "COMMANDES");
    panneau_texte(p, "%s↑↓←→%s se déplacer", C(ACCENT), C(DISCRET));
    panneau_texte(p, "%sC%s casser    %sP%s pause", C(ACCENT), C(DISCRET),
                  C(ACCENT), C(DISCRET));
    panneau_texte(p, "%sS%s sauvegarder", C(ACCENT), C(DISCRET));
    panneau_texte(p, "%sR%s recommencer (-1 %s)", C(ACCENT), C(DISCRET),
                  SYMBOLE_VIE);
    panneau_texte(p, "%sÉchap%s retour au menu", C(ACCENT), C(DISCRET));
    panneau_fin(p);
}

/*
 * Affiche, à la place d'une ligne du plateau, un bandeau (mode pause).
 *   IN  texte : texte du bandeau, centré sur la largeur du plateau
 */
static void ligne_bandeau(const char *texte)
{
    int largeur = 2 * COLONNES;
    int avant = (largeur - largeur_visible(texte)) / 2;

    printf("%s", C(SELECTION));
    espaces(avant);
    printf("%s", texte);
    espaces(largeur - avant - largeur_visible(texte));
}

void afficher_plateau(const Niveau *n, const Hud *hud)
{
    static Panneau panneau;
    char section[128];
    int ecoules = (int)(n->temps_ms / UNITE_TEMPS_MS);
    int fy, x, nb_lignes;

    if (ecoules > UNITES_TEMPS) {
        ecoules = UNITES_TEMPS;
    }
    construire_panneau(&panneau, n, hud);

    term_debut_image();
    snprintf(section, sizeof section, "Niveau %d/%d · %s", n->numero,
             hud->total, n->nom);
    barre_titre(section, hud->en_pause ? "▌▌ PAUSE" : "");
    ligne_vide();

    /* Le plateau et son cadre-chronomètre font LIGNES + 2 lignes ; le
     * panneau d'état peut être plus haut. */
    nb_lignes = LIGNES + 2 > panneau.nb ? LIGNES + 2 : panneau.nb;
    for (fy = 0; fy < nb_lignes; fy++) {
        Couleur couleur = COULEUR_NORMAL;
        int y = fy - 1;                 /* ligne du plateau (-1 : cadre haut) */

        printf(MARGE);
        if (fy == 0) {
            /* cadre du haut : cases 0 à COLONNES-1, de gauche à droite */
            choisir_couleur(&couleur, COULEUR_CADRE);
            printf(" ▄");
            for (x = 0; x < COLONNES; x++) {
                choisir_couleur(&couleur, couleur_unite(x, ecoules));
                printf("▄▄");
            }
            choisir_couleur(&couleur, COULEUR_CADRE);
            printf("▄ ");
        } else if (fy == LIGNES + 1) {
            /* cadre du bas : parcouru de droite à gauche */
            choisir_couleur(&couleur, COULEUR_CADRE);
            printf(" ▀");
            for (x = 0; x < COLONNES; x++) {
                choisir_couleur(&couleur, couleur_unite(
                    COLONNES + LIGNES + (COLONNES - 1 - x), ecoules));
                printf("▀▀");
            }
            choisir_couleur(&couleur, COULEUR_CADRE);
            printf("▀ ");
        } else if (fy <= LIGNES) {
            /* côté gauche (parcouru de bas en haut), plateau, côté droit
             * (parcouru de haut en bas) */
            choisir_couleur(&couleur, couleur_unite(
                2 * COLONNES + LIGNES + (LIGNES - 1 - y), ecoules));
            printf(" █");
            if (hud->en_pause && (y == LIGNES / 2 - 1 || y == LIGNES / 2)) {
                ligne_bandeau(y == LIGNES / 2 - 1 ? "▌▌  PAUSE"
                                                  : "P pour reprendre");
                couleur = COULEUR_SELECTION;
            } else {
                for (x = 0; x < COLONNES; x++) {
                    Couleur voulue;
                    const char *aspect = aspect_case(n, x, y, &voulue);

                    if (hud->en_pause) {
                        voulue = COULEUR_GRIS;      /* plateau grisé */
                    }
                    choisir_couleur(&couleur, voulue);
                    printf("%s", aspect);
                }
            }
            choisir_couleur(&couleur, couleur_unite(COLONNES + y, ecoules));
            printf("█ ");
        } else {
            espaces(2 * COLONNES + 4);  /* sous le plateau, à côté du panneau */
        }
        choisir_couleur(&couleur, COULEUR_NORMAL);
        if (fy < panneau.nb) {
            espaces(3);
            printf("%s", panneau.l[fy]);
        }
        term_fin_ligne();
    }

    ligne_vide();
    if (hud->en_pause) {
        ligne("%s▌▌ Jeu en pause%s : la balle, les blocs et le chronomètre "
              "sont figés.", C(ACCENT), C(DISCRET));
    } else if (hud->message[0] != '\0') {
        ligne("%s%s %s", term_couleur(hud->couleur_message), SYMBOLE_CHOIX,
              hud->message);
    } else {
        ligne_vide();
    }
    ligne_vide();
    /* légende : chaque symbole fait 2 colonnes, suivi d'une espace */
    ligne("%s%s%s héros  %s%s%s oiseau  %s%s%s balle  %s%s%s invincible  "
          "%s%s%s cassable  %s%s%s poussable",
          C(VERT), AFF_HEROS, C(DISCRET), C(JAUNE), AFF_OISEAU, C(DISCRET),
          C(MAGENTA), AFF_BALLE, C(DISCRET), C(MUR), AFF_INVINCIBLE, C(DISCRET),
          C(ORANGE), AFF_CASSABLE, C(DISCRET), C(ACCENT), AFF_POUSSABLE,
          C(DISCRET));
    ligne("%s%s%s flèche  %s%s%s piège  %s%s%s%s%s%s clignotant  "
          "%s▄▄%s chronomètre : 1 case = 2 s",
          C(CYAN), AFF_FLECHE_NEUVE, C(DISCRET), C(ROUGE), AFF_PIEGE, C(DISCRET),
          C(BLEU), AFF_CLIGNOTANT, C(DISCRET), C(PIEGE_OFF),
          AFF_CLIGNOTANT_ABSENT, C(DISCRET), C(DEGRADE_3), C(DISCRET));
    term_fin_image();
}

/* ======================================================================== */
/* Menu principal                                                            */
/* ======================================================================== */

/* Logo "PLUMES" : chaque lettre fait 6 lignes. Les blocs pleins sont
 * colorés en dégradé, les traits (╗ ║ ═ ...) forment une ombre foncée. */
static const char *const LOGO[6][6] = {
    { "██████╗ ",    "██╔══██╗",    "██████╔╝",    "██╔═══╝ ",    "██║     ",    "╚═╝     "    },
    { "██╗     ",    "██║     ",    "██║     ",    "██║     ",    "███████╗",    "╚══════╝"    },
    { "██╗   ██╗",   "██║   ██║",   "██║   ██║",   "██║   ██║",   "╚██████╔╝",   " ╚═════╝ "   },
    { "███╗   ███╗", "████╗ ████║", "██╔████╔██║", "██║╚██╔╝██║", "██║ ╚═╝ ██║", "╚═╝     ╚═╝" },
    { "███████╗",    "██╔════╝",    "█████╗  ",    "██╔══╝  ",    "███████╗",    "╚══════╝"    },
    { "███████╗",    "██╔════╝",    "███████╗",    "╚════██║",    "███████║",    "╚══════╝"    }
};

/* Affiche le logo centré, ligne par ligne, avec un dégradé de violet. */
static void afficher_logo(void)
{
    static const Couleur DEGRADE[6] = {
        COULEUR_DEGRADE_1, COULEUR_DEGRADE_2, COULEUR_DEGRADE_3,
        COULEUR_DEGRADE_4, COULEUR_DEGRADE_5, COULEUR_DEGRADE_6
    };
    int rang, lettre, largeur = 0;

    for (lettre = 0; lettre < 6; lettre++) {
        largeur += largeur_visible(LOGO[lettre][0]);
    }
    for (rang = 0; rang < 6; rang++) {
        Couleur couleur = COULEUR_NORMAL;

        printf(MARGE);
        espaces((LARGEUR_ECRAN - largeur) / 2);
        for (lettre = 0; lettre < 6; lettre++) {
            const char *s = LOGO[lettre][rang];

            while (*s != '\0') {
                /* longueur du caractère UTF-8 d'après son premier octet */
                unsigned char c = (unsigned char)*s;
                int octets = c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4;

                if (*s != ' ') {
                    choisir_couleur(&couleur, strncmp(s, "█", 3) == 0
                                              ? DEGRADE[rang] : COULEUR_OMBRE);
                }
                fwrite(s, 1, (size_t)octets, stdout);
                s += octets;
            }
        }
        printf("%s", C(NORMAL));
        term_fin_ligne();
    }
}

/* Libellés du menu principal, dans l'ordre des MENU_xxx */
static const char *const MENU_LIBELLES[MENU_NB_CHOIX] = {
    "Règles du jeu", "Nouvelle partie", "Charger une partie",
    "Mot de passe", "Scores", "Quitter"
};

void ecran_menu(int nb_niveaux, int selection, const Score *record)
{
    static Panneau menu, atouts;
    static const char *const aide[] = {
        "↑↓", "choisir", "Entrée", "valider", "1-6", "accès direct",
        "Échap", "quitter"
    };
    static const char *const DESCRIPTIONS[MENU_NB_CHOIX] = {
        "Les blocs, la balle, le chronomètre et le calcul du score.",
        "Commencez au niveau 1 avec 3 vies et 120 s par niveau.",
        "Reprenez une partie sauvegardée (touche S pendant le jeu).",
        "Accédez directement à un niveau grâce à son code d'accès.",
        "Le tableau des meilleurs scores.",
        "Quitter le jeu. À bientôt !"
    };
    char texte[PANNEAU_OCTETS];
    int i;

    term_debut_image();
    ligne_vide();
    afficher_logo();
    ligne_centree(COULEUR_ACCENT, "~ la revanche · sauvez les quatre oiseaux ~");
    ligne_vide();

    /* menu à gauche ; sur la ligne sélectionnée, pas de couleur interne :
     * le fond de sélection doit couvrir toute la ligne */
    panneau_debut(&menu, 30, "MENU");
    for (i = 0; i < MENU_NB_CHOIX; i++) {
        if (i == selection) {
            snprintf(texte, sizeof texte, "%s %d  %s", SYMBOLE_CHOIX, i + 1,
                     MENU_LIBELLES[i]);
            panneau_contenu(&menu, COULEUR_SELECTION, texte);
        } else {
            panneau_texte(&menu, "  %s%d%s  %s", C(ACCENT), i + 1, C(TEXTE),
                          MENU_LIBELLES[i]);
        }
    }
    panneau_fin(&menu);

    /* fonctionnalités du jeu à droite */
    panneau_debut(&atouts, 44, "FONCTIONNALITÉS");
    panneau_texte(&atouts, "%s%s%s %d niveaux · 4 oiseaux en 120 s",
                  C(JAUNE), SYMBOLE_OISEAU, C(TEXTE), nb_niveaux);
    panneau_texte(&atouts, "%s●%s Balle qui rebondit en diagonale",
                  C(MAGENTA), C(TEXTE));
    panneau_texte(&atouts, "%s▬%s Blocs cassables, poussables, flèches",
                  C(ACCENT), C(TEXTE));
    panneau_texte(&atouts, "%s♣%s Pièges mortels, blocs clignotants",
                  C(ROUGE), C(TEXTE));
    panneau_texte(&atouts, "%s%s%s %d vies · score = temps restant x %d",
                  C(ROUGE), SYMBOLE_VIE, C(TEXTE), VIES_DEPART,
                  POINTS_PAR_SECONDE);
    panneau_texte(&atouts, "%s■%s Sauvegarde, codes d'accès, top %d",
                  C(BLEU), C(TEXTE), SCORES_MAX);
    panneau_fin(&atouts);

    afficher_panneaux(&menu, &atouts, 0);
    ligne_vide();
    ligne("%s%s %s%s", C(ACCENT), SYMBOLE_CHOIX, C(TEXTE),
          DESCRIPTIONS[selection]);
    if (record != NULL) {
        ligne("%s%s%s Record : %s%d%s points par %s%s%s (niveau %d)",
              C(JAUNE), SYMBOLE_OISEAU, C(DISCRET), C(JAUNE), record->score,
              C(DISCRET), C(TEXTE), record->nom, C(DISCRET), record->niveau);
    } else {
        ligne("%s%s%s Aucun record pour l'instant : à vous de jouer !",
              C(JAUNE), SYMBOLE_OISEAU, C(DISCRET));
    }
    ligne_vide();
    ligne_aide(aide, 4);
    term_fin_image();
}

/* ======================================================================== */
/* Règles                                                                    */
/* ======================================================================== */

/*
 * Ligne du tableau des éléments : symbole coloré, nom, description.
 *   IN/OUT p           : panneau
 *   IN     couleur     : couleur du symbole
 *   IN     symbole     : apparence (2 colonnes)
 *   IN     nom         : nom de l'élément
 *   IN     description : rôle de l'élément
 */
static void ligne_element(Panneau *p, Couleur couleur, const char *symbole,
                          const char *nom, const char *description)
{
    char texte[PANNEAU_OCTETS] = "";

    ajouter(texte, sizeof texte, term_couleur(couleur));
    ajouter_cale(texte, sizeof texte, symbole, 3);
    ajouter(texte, sizeof texte, C(TEXTE));
    ajouter_cale(texte, sizeof texte, nom, 12);
    ajouter(texte, sizeof texte, C(DISCRET));
    ajouter(texte, sizeof texte, description);
    panneau_contenu(p, COULEUR_TEXTE, texte);
}

void ecran_regles(void)
{
    static Panneau elements, regles, commandes;
    static const char *const aide[] = { "une touche", "retour au menu" };

    term_debut_image();
    barre_titre("Règles du jeu", "");
    ligne_vide();

    panneau_debut(&elements, 41, "LE PLATEAU");
    ligne_element(&elements, COULEUR_VERT, AFF_HEROS, "Héros", "c'est vous");
    ligne_element(&elements, COULEUR_JAUNE, AFF_OISEAU, "Oiseau",
                  "à récupérer (4)");
    ligne_element(&elements, COULEUR_MAGENTA, AFF_BALLE, "Balle",
                  "traverse tout, tue");
    ligne_element(&elements, COULEUR_MUR, AFF_INVINCIBLE, "Invincible",
                  "mur, indestructible");
    ligne_element(&elements, COULEUR_ORANGE, AFF_CASSABLE, "Cassable",
                  "touche C pour casser");
    ligne_element(&elements, COULEUR_ACCENT, AFF_POUSSABLE, "Poussable",
                  "une case, une fois");
    ligne_element(&elements, COULEUR_CYAN, AFF_FLECHE_NEUVE, "Flèche",
                  "poussée, file au loin");
    ligne_element(&elements, COULEUR_ROUGE, AFF_PIEGE, "Piège",
                  "mortel au contact");
    ligne_element(&elements, COULEUR_BLEU, AFF_CLIGNOTANT, "Clignotant",
                  "apparaît / disparaît");

    panneau_debut(&regles, 33, "RÈGLES");
    panneau_texte(&regles, "Sauvez les %s4 oiseaux%s en", C(JAUNE), C(TEXTE));
    panneau_texte(&regles, "moins de %s%ld secondes%s.", C(JAUNE),
                  TEMPS_NIVEAU_MS / 1000, C(TEXTE));
    panneau_texte(&regles, "La balle va en diagonale,");
    panneau_texte(&regles, "rebondit sur les bords et");
    panneau_texte(&regles, "traverse tous les blocs.");
    panneau_texte(&regles, "Touché ou temps écoulé :");
    panneau_texte(&regles, "%s-1 vie%s, le niveau recommence.", C(ROUGE),
                  C(TEXTE));
    panneau_texte(&regles, "%s%d vies%s pour toute la partie.", C(ROUGE),
                  VIES_DEPART, C(TEXTE));
    panneau_texte(&regles, "Score = secondes restantes");
    panneau_texte(&regles, "x %d, cumulé de niveau en", POINTS_PAR_SECONDE);
    panneau_texte(&regles, "niveau.");

    panneau_completer(&elements, regles.nb);
    panneau_completer(&regles, elements.nb);
    panneau_fin(&elements);
    panneau_fin(&regles);
    afficher_panneaux(&elements, &regles, 0);
    ligne_vide();

    panneau_debut(&commandes, LARGEUR_ECRAN, "COMMANDES");
    panneau_texte(&commandes, "%s ↑↓←→ %s se déplacer    %s C %s casser le bloc "
                  "d'en face    %s P %s pause",
                  C(TOUCHE), C(DISCRET), C(TOUCHE), C(DISCRET), C(TOUCHE),
                  C(DISCRET));
    panneau_texte(&commandes, "%s S %s sauvegarder et quitter    %s R %s "
                  "recommencer (-1 vie)    %s Échap %s menu",
                  C(TOUCHE), C(DISCRET), C(TOUCHE), C(DISCRET), C(TOUCHE),
                  C(DISCRET));
    panneau_fin(&commandes);
    afficher_panneaux(&commandes, NULL, 0);

    ligne_vide();
    ligne_aide(aide, 1);
    term_fin_image();
}

/* ======================================================================== */
/* Saisie, scores, messages                                                  */
/* ======================================================================== */

/*
 * Remplit un panneau avec un texte découpé en lignes, mot par mot.
 *   IN/OUT p     : panneau déjà commencé
 *   IN     texte : texte à découper
 */
static void panneau_paragraphe(Panneau *p, const char *texte)
{
    char ligne_texte[PANNEAU_OCTETS] = "";
    const char *mot = texte;
    int interieur = p->largeur - 4;

    while (*mot != '\0') {
        char un_mot[PANNEAU_OCTETS];
        size_t longueur = strcspn(mot, " ");

        if (longueur >= sizeof un_mot) {
            longueur = sizeof un_mot - 1;
        }
        memcpy(un_mot, mot, longueur);
        un_mot[longueur] = '\0';
        if (ligne_texte[0] != '\0'
            && largeur_visible(ligne_texte) + 1 + largeur_visible(un_mot)
               > interieur) {
            panneau_texte(p, "%s", ligne_texte);
            ligne_texte[0] = '\0';
        }
        if (ligne_texte[0] != '\0') {
            ajouter(ligne_texte, sizeof ligne_texte, " ");
        }
        ajouter(ligne_texte, sizeof ligne_texte, un_mot);
        mot += longueur;
        while (*mot == ' ') {
            mot++;
        }
    }
    if (ligne_texte[0] != '\0') {
        panneau_texte(p, "%s", ligne_texte);
    }
}

void ecran_saisie(const char *titre, const char *explication,
                  const char *question)
{
    static Panneau cadre;

    term_debut_image();
    barre_titre(titre, "");
    ligne_vide();
    panneau_debut(&cadre, LARGEUR_ECRAN, titre);
    panneau_paragraphe(&cadre, explication);
    panneau_fin(&cadre);
    afficher_panneaux(&cadre, NULL, 0);
    ligne_vide();
    ligne("%s(laissez vide puis appuyez sur Entrée pour annuler)", C(DISCRET));
    ligne_vide();
    /* la saisie se fait juste après cette invite (voir main.c) */
    printf(MARGE "%s%s %s%s : %s", C(ACCENT), SYMBOLE_CHOIX, C(TEXTE),
           question, C(JAUNE));
    term_fin_image();
}

void ecran_scores(const Score scores[], int nb, int rang_surligne)
{
    static Panneau tableau;
    static const char *const aide[] = { "une touche", "retour au menu" };
    char texte[PANNEAU_OCTETS], s[96];
    int i;

    term_debut_image();
    barre_titre("Scores", "");
    ligne_vide();

    panneau_debut(&tableau, 60, "MEILLEURS SCORES");
    if (nb == 0) {
        panneau_texte(&tableau, "");
        panneau_texte(&tableau, "Aucun score enregistré pour l'instant.");
        panneau_texte(&tableau, "%sÀ vous de jouer !", C(ACCENT));
        panneau_texte(&tableau, "");
    } else {
        snprintf(texte, sizeof texte, "%-9s%-21s%7s   %s",
                 "  Rang", "Joueur", "Score", "Niveau");
        panneau_contenu(&tableau, COULEUR_DISCRET, texte);
        panneau_separateur(&tableau, NULL);
        for (i = 0; i < nb; i++) {
            int actif = (i + 1 == rang_surligne);
            Couleur medaille = i == 0 ? COULEUR_JAUNE
                             : i == 1 ? COULEUR_ARGENT
                             : i == 2 ? COULEUR_BRONZE : COULEUR_DISCRET;

            /* sur la ligne surlignée, pas de couleur interne : le fond
             * de sélection doit couvrir toute la ligne */
            texte[0] = '\0';
            snprintf(s, sizeof s, "%s%s %3d.   %s",
                     actif ? "" : term_couleur(medaille),
                     i < 3 ? SYMBOLE_OISEAU : " ", i + 1, actif ? "" : C(TEXTE));
            ajouter(texte, sizeof texte, s);
            ajouter_cale(texte, sizeof texte, scores[i].nom, 21);
            snprintf(s, sizeof s, "%s%7d   %s%4d", actif ? "" : C(JAUNE),
                     scores[i].score, actif ? "" : C(DISCRET), scores[i].niveau);
            ajouter(texte, sizeof texte, s);
            if (actif) {
                ajouter(texte, sizeof texte, "    ◄ vous");
            }
            panneau_contenu(&tableau, actif ? COULEUR_SELECTION : COULEUR_TEXTE,
                            texte);
        }
    }
    panneau_fin(&tableau);
    afficher_panneaux(&tableau, NULL, (LARGEUR_ECRAN - 60) / 2);

    ligne_vide();
    ligne_aide(aide, 1);
    term_fin_image();
}

void ecran_message(const char *titre, const char *texte)
{
    static Panneau cadre;

    term_debut_image();
    barre_titre(titre, "");
    ligne_vide();
    panneau_debut(&cadre, LARGEUR_ECRAN, titre);
    panneau_paragraphe(&cadre, texte);
    panneau_fin(&cadre);
    afficher_panneaux(&cadre, NULL, 0);
    invite_touche("continuer");
    term_fin_image();
}

/* ======================================================================== */
/* Fin de niveau, fin de partie                                              */
/* ======================================================================== */

#define LARGEUR_BILAN 56
#define RETRAIT_BILAN ((LARGEUR_ECRAN - LARGEUR_BILAN) / 2)

void ecran_fin_niveau(const Niveau *n, int total, const Bilan *bilan,
                      const Partie *partie, const char *mdp_suivant)
{
    static Panneau cadre;
    char section[96], texte[PANNEAU_OCTETS], temps[16];
    long secondes = bilan->temps_restant_ms / 1000;

    term_debut_image();
    snprintf(section, sizeof section, "Niveau %d/%d terminé", n->numero, total);
    barre_titre(section, "");
    ligne_vide();
    ligne_centree(COULEUR_JAUNE, "♫ ♫ ♫   O I S E A U X   S A U V É S   ♫ ♫ ♫");
    ligne_centree(COULEUR_DISCRET, n->nom);
    ligne_vide();

    panneau_debut(&cadre, LARGEUR_BILAN, "BILAN DU NIVEAU");
    format_temps(temps, sizeof temps, secondes * 1000);
    texte[0] = '\0';
    barre_progression(texte, sizeof texte, bilan->temps_restant_ms,
                      TEMPS_NIVEAU_MS, 20);
    ajouter(texte, sizeof texte, "  ");
    ajouter(texte, sizeof texte, temps);
    panneau_gauche_droite(&cadre, "Temps restant", texte);
    snprintf(texte, sizeof texte, "%ld s x %d = %s+%d", secondes,
             POINTS_PAR_SECONDE, C(JAUNE), bilan->points);
    panneau_gauche_droite(&cadre, "Points du niveau", texte);
    panneau_separateur(&cadre, NULL);
    snprintf(texte, sizeof texte, "%s%d", C(JAUNE), partie->score);
    panneau_gauche_droite(&cadre, "Score total", texte);
    texte[0] = '\0';
    coeurs(texte, sizeof texte, partie->vies);
    panneau_gauche_droite(&cadre, "Vies", texte);
    if (n->numero < total) {
        panneau_separateur(&cadre, "NIVEAU SUIVANT");
        snprintf(texte, sizeof texte, "%s%s", C(JAUNE),
                 mdp_suivant[0] ? mdp_suivant : "-");
        panneau_gauche_droite(&cadre, "Code d'accès direct", texte);
    }
    panneau_fin(&cadre);
    afficher_panneaux(&cadre, NULL, RETRAIT_BILAN);

    invite_touche(n->numero < total ? "niveau suivant" : "continuer");
    term_fin_image();
}

void ecran_fin_partie(int victoire, int niveau_atteint, const Partie *partie,
                      int record)
{
    static Panneau cadre;
    char texte[PANNEAU_OCTETS];

    term_debut_image();
    barre_titre(victoire ? "Victoire" : "Game Over", "");
    ligne_vide();
    ligne_vide();
    if (victoire) {
        ligne_centree(COULEUR_JAUNE, "♫ ♫ ♫   V I C T O I R E   ♫ ♫ ♫");
        ligne_centree(COULEUR_ACCENT, "Tous les oiseaux sont sauvés !");
    } else {
        ligne_centree(COULEUR_ROUGE, "G A M E   O V E R");
        snprintf(texte, sizeof texte, "Plus de vies : la partie s'arrête au "
                 "niveau %d.", niveau_atteint);
        ligne_centree(COULEUR_DISCRET, texte);
    }
    ligne_vide();

    panneau_debut(&cadre, LARGEUR_BILAN, "RÉSULTAT");
    snprintf(texte, sizeof texte, "%d", niveau_atteint);
    panneau_gauche_droite(&cadre, "Dernier niveau joué", texte);
    snprintf(texte, sizeof texte, "%s%d", C(JAUNE), partie->score);
    panneau_gauche_droite(&cadre, "Score final", texte);
    panneau_fin(&cadre);
    afficher_panneaux(&cadre, NULL, RETRAIT_BILAN);

    if (record) {
        /* le nom est saisi juste après cette invite (voir main.c) */
        ligne_vide();
        printf(MARGE);
        espaces(RETRAIT_BILAN);
        printf("%s%s Nouveau record !%s Votre nom : %s", C(JAUNE),
               SYMBOLE_OISEAU, C(ACCENT), C(TEXTE));
    } else {
        invite_touche("retour au menu");
    }
    term_fin_image();
}
