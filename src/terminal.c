#define _POSIX_C_SOURCE 200809L

#include "terminal.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int couleurs_actives = 1;
static int initialise = 0;

static const char *const CODES_COULEUR[] = {
    "\033[0m",
    "\033[0;38;5;242m",
    "\033[0;1;38;5;203m",
    "\033[0;1;38;5;84m",
    "\033[0;1;38;5;220m",
    "\033[0;38;5;75m",
    "\033[0;1;38;5;213m",
    "\033[0;38;5;87m",
    "\033[0;1;38;5;225m",
    "\033[0;38;5;189m",
    "\033[0;38;5;103m",
    "\033[0;38;5;98m",
    "\033[0;1;38;5;177m",
    "\033[0;38;5;92m",
    "\033[0;38;5;237m",
    "\033[0;1;38;5;209m",
    "\033[0;38;5;61m",
    "\033[0;1;38;5;252m",
    "\033[0;1;38;5;173m",
    "\033[0;1;38;5;231;48;5;55m",
    "\033[0;38;5;183;48;5;55m",
    "\033[0;1;38;5;231;48;5;98m",
    "\033[0;38;5;54m",
    "\033[0;38;5;93m",
    "\033[0;38;5;99m",
    "\033[0;38;5;135m",
    "\033[0;38;5;141m",
    "\033[0;38;5;177m",
    "\033[0;38;5;183m",
    "\033[0;1;38;5;231;48;5;60m"
};

const char *term_couleur(Couleur c)
{
    return couleurs_actives ? CODES_COULEUR[c] : "";
}

int term_attendre_touche(void)
{
    int t;

    fflush(stdout);
    while ((t = term_lire_touche()) == TOUCHE_AUCUNE) {
        term_pause_ms(10);
    }
    return t;
}

void term_vider_touches(void)
{
    while (term_lire_touche() != TOUCHE_AUCUNE) {
    }
}

static void couper_fin_ligne(char *s)
{
    s[strcspn(s, "\r\n")] = '\0';
}

#ifdef _WIN32

#include <conio.h>
#include <io.h>
#include <windows.h>

#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
#endif

static HANDLE sortie;
static DWORD  mode_initial;
static UINT   page_code_initiale;
static DWORD  tick_depart;

int term_init(void)
{
    DWORD mode;

    if (!_isatty(_fileno(stdin)) || !_isatty(_fileno(stdout))) {
        return 0;
    }
    sortie = GetStdHandle(STD_OUTPUT_HANDLE);
    if (!GetConsoleMode(sortie, &mode_initial)) {
        return 0;
    }

    mode = mode_initial | ENABLE_VIRTUAL_TERMINAL_PROCESSING;
    couleurs_actives = SetConsoleMode(sortie, mode) ? 1 : 0;

    page_code_initiale = GetConsoleOutputCP();
    SetConsoleOutputCP(CP_UTF8);

    tick_depart = GetTickCount();
    setvbuf(stdout, NULL, _IOFBF, 1 << 16);
    initialise = 1;
    atexit(term_restaurer);
    term_curseur(0);
    return 1;
}

void term_restaurer(void)
{
    if (!initialise) {
        return;
    }
    initialise = 0;
    printf("%s", term_couleur(COULEUR_NORMAL));
    fflush(stdout);
    term_curseur(1);
    SetConsoleMode(sortie, mode_initial);
    SetConsoleOutputCP(page_code_initiale);
}

int term_lire_touche(void)
{
    int c;

    if (!_kbhit()) {
        return TOUCHE_AUCUNE;
    }
    c = _getch();
    if (c == 0 || c == 224) {
        switch (_getch()) {
        case 72: return TOUCHE_HAUT;
        case 80: return TOUCHE_BAS;
        case 75: return TOUCHE_GAUCHE;
        case 77: return TOUCHE_DROITE;
        default: return TOUCHE_AUTRE;
        }
    }
    if (c == 27) {
        return TOUCHE_ECHAP;
    }
    if (c == '\r' || c == '\n') {
        return TOUCHE_ENTREE;
    }
    if (c >= 32 && c < 127) {
        return tolower(c);
    }
    return TOUCHE_AUTRE;
}

void term_lire_ligne(char *tampon, size_t taille)
{
    term_vider_touches();
    term_curseur(1);
    fflush(stdout);
    if (fgets(tampon, (int)taille, stdin) == NULL) {
        tampon[0] = '\0';
    }
    couper_fin_ligne(tampon);
    term_curseur(0);
}

void term_effacer(void)
{
    fflush(stdout);
    if (couleurs_actives) {
        printf("\033[2J\033[H");
    } else {
        system("cls");
    }
}

void term_debut_image(void)
{
    if (couleurs_actives) {
        printf("\033[H");
    } else {
        term_effacer();
    }
}

void term_fin_ligne(void)
{
    printf(couleurs_actives ? "\033[K\n" : "\n");
}

void term_fin_image(void)
{
    if (couleurs_actives) {
        printf("\033[J");
    }
    fflush(stdout);
}

void term_curseur(int visible)
{
    CONSOLE_CURSOR_INFO info;

    fflush(stdout);
    if (GetConsoleCursorInfo(sortie, &info)) {
        info.bVisible = visible ? TRUE : FALSE;
        SetConsoleCursorInfo(sortie, &info);
    }
}

static int taille_fenetre(int *largeur, int *hauteur)
{
    CONSOLE_SCREEN_BUFFER_INFO info;

    if (!GetConsoleScreenBufferInfo(sortie, &info)) {
        return 0;
    }
    *largeur = info.srWindow.Right - info.srWindow.Left + 1;
    *hauteur = info.srWindow.Bottom - info.srWindow.Top + 1;
    return 1;
}

int term_largeur(void)
{
    int l, h;

    return taille_fenetre(&l, &h) ? l : 80;
}

int term_hauteur(void)
{
    int l, h;

    return taille_fenetre(&l, &h) ? h : 25;
}

long term_millis(void)
{
    return (long)(GetTickCount() - tick_depart);
}

void term_pause_ms(int ms)
{
    Sleep((DWORD)ms);
}

#else

#include <signal.h>
#include <sys/ioctl.h>
#include <sys/select.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>

static struct termios termios_initial;
static struct timespec instant_depart;

static void appliquer_mode(int jeu)
{
    struct termios t = termios_initial;

    if (jeu) {
        t.c_lflag &= ~(tcflag_t)(ICANON | ECHO);
        t.c_cc[VMIN] = 0;
        t.c_cc[VTIME] = 0;
    }
    tcsetattr(STDIN_FILENO, TCSANOW, &t);
}

static void sur_signal(int numero)
{
    static const char remise_a_zero[] = "\033[0m\033[?25h\n";

    if (initialise) {
        tcsetattr(STDIN_FILENO, TCSANOW, &termios_initial);
        if (write(STDOUT_FILENO, remise_a_zero, sizeof remise_a_zero - 1) < 0) {
        }
    }
    _exit(128 + numero);
}

int term_init(void)
{
    if (!isatty(STDIN_FILENO) || !isatty(STDOUT_FILENO)) {
        return 0;
    }
    if (tcgetattr(STDIN_FILENO, &termios_initial) != 0) {
        return 0;
    }
    clock_gettime(CLOCK_MONOTONIC, &instant_depart);
    setvbuf(stdout, NULL, _IOFBF, 1 << 16);

    initialise = 1;
    atexit(term_restaurer);
    signal(SIGINT, sur_signal);
    signal(SIGTERM, sur_signal);
    signal(SIGHUP, sur_signal);

    appliquer_mode(1);
    term_curseur(0);
    return 1;
}

void term_restaurer(void)
{
    if (!initialise) {
        return;
    }
    initialise = 0;
    printf("%s", term_couleur(COULEUR_NORMAL));
    term_curseur(1);
    fflush(stdout);
    tcsetattr(STDIN_FILENO, TCSANOW, &termios_initial);
}

static int lire_octet(int attente_ms)
{
    fd_set lecture;
    struct timeval delai;
    unsigned char c;

    FD_ZERO(&lecture);
    FD_SET(STDIN_FILENO, &lecture);
    delai.tv_sec = 0;
    delai.tv_usec = attente_ms * 1000;
    if (select(STDIN_FILENO + 1, &lecture, NULL, NULL, &delai) <= 0) {
        return -1;
    }
    if (read(STDIN_FILENO, &c, 1) != 1) {
        return -1;
    }
    return c;
}

int term_lire_touche(void)
{
    int c = lire_octet(0);

    if (c < 0) {
        return TOUCHE_AUCUNE;
    }
    if (c == 27) {
        int c1 = lire_octet(30);
        int c2;

        if (c1 < 0) {
            return TOUCHE_ECHAP;
        }
        if (c1 != '[' && c1 != 'O') {
            return TOUCHE_AUTRE;
        }
        c2 = lire_octet(30);
        switch (c2) {
        case 'A': return TOUCHE_HAUT;
        case 'B': return TOUCHE_BAS;
        case 'C': return TOUCHE_DROITE;
        case 'D': return TOUCHE_GAUCHE;
        default:
            while (c2 >= 0 && !(c2 >= 64 && c2 <= 126)) {
                c2 = lire_octet(5);
            }
            return TOUCHE_AUTRE;
        }
    }
    if (c == '\r' || c == '\n') {
        return TOUCHE_ENTREE;
    }
    if (c >= 32 && c < 127) {
        return tolower(c);
    }
    return TOUCHE_AUTRE;
}

void term_lire_ligne(char *tampon, size_t taille)
{
    tcflush(STDIN_FILENO, TCIFLUSH);
    appliquer_mode(0);
    term_curseur(1);
    fflush(stdout);
    if (fgets(tampon, (int)taille, stdin) == NULL) {
        tampon[0] = '\0';
        clearerr(stdin);
    }
    couper_fin_ligne(tampon);
    appliquer_mode(1);
    term_curseur(0);
}

void term_effacer(void)
{
    printf("\033[2J\033[H");
}

void term_debut_image(void)
{
    printf("\033[H");
}

void term_fin_ligne(void)
{
    printf("\033[K\n");
}

void term_fin_image(void)
{
    printf("\033[J");
    fflush(stdout);
}

void term_curseur(int visible)
{
    printf(visible ? "\033[?25h" : "\033[?25l");
    fflush(stdout);
}

int term_largeur(void)
{
#ifdef TIOCGWINSZ
    struct winsize w;

    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &w) == 0 && w.ws_col > 0) {
        return w.ws_col;
    }
#endif
    return 80;
}

int term_hauteur(void)
{
#ifdef TIOCGWINSZ
    struct winsize w;

    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &w) == 0 && w.ws_row > 0) {
        return w.ws_row;
    }
#endif
    return 24;
}

long term_millis(void)
{
    struct timespec t;

    clock_gettime(CLOCK_MONOTONIC, &t);
    return (long)(t.tv_sec - instant_depart.tv_sec) * 1000L
         + (t.tv_nsec - instant_depart.tv_nsec) / 1000000L;
}

void term_pause_ms(int ms)
{
    struct timespec duree;

    duree.tv_sec = ms / 1000;
    duree.tv_nsec = (long)(ms % 1000) * 1000000L;
    nanosleep(&duree, NULL);
}

#endif
