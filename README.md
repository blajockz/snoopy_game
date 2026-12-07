# PLUMES · la revanche

Projet de programmation en C (ING3) : un jeu de réflexion en **temps réel**,
entièrement en **mode console**, sans bibliothèque externe. Le héros `☺` doit
récupérer les **4 oiseaux** `♫` de chaque niveau en moins de **120 secondes**,
sans se faire toucher par la **balle** `●` qui rebondit en diagonale, en
poussant, cassant et contournant des blocs.

L'interface est en violet : logo en dégradé, menus parcourus aux flèches,
panneaux encadrés et un **cadre-chronomètre** autour du plateau. Chaque case
du cadre vaut 2 secondes et s'éteint quand le temps passe.

```
   ♫ PLUMES │ Niveau 6/6 · Le grand final

   ▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄    ╭─ PARTIE ─────────────────╮
   █· · ██· · · · · · · · · · · · · · ██· ♫ █    │ Vies               ♥ ♥ ♥ │
   █· · ██· ♣ · ▒▒· · · · · · ▒▒· ♣ · ██· · █    │ Score              12300 │
   ███· ██· ▬▬· ████░░· · ░░████· ▬▬· ██· ███    │ Temps              01:37 │
   █· ◄►· · · · · · · · · · · · · · · · ◄◄· █    │ Oiseaux         ♫♫♫♫ 1/4 │
   ███████· · · ♣ · · ☺ · · · ♣ ● · · ███████    │ Niveau        ■■■■■■ 6/6 │
   ███████· · ● ♣ · · · · · · ♣ · · · ███████    │ Code              FINALE │
   █· ◄►· · · · · · · · · · · · · · · · ◄►· █    ├─ COMMANDES ──────────────┤
   ███· ██· ▬▬· ████░░· · ░░████· ▬▬· ██· ███    │ ↑↓←→ se déplacer         │
   █· · ██· ♣ · ▒▒· · · · · · ▒▒· ♣ · ██· · █    │ C casser    P pause      │
   █♫ · ██· · · · · · · · · · · · · · ██· ♫ █    │ S sauvegarder            │
   ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀    │ R recommencer (-1 ♥)     │
                                                 │ Échap retour au menu     │
                                                 ╰──────────────────────────╯
```

## 1. Compiler et lancer

Le jeu se lance **depuis le dossier du projet** (il lit le dossier `niveaux/`).
Terminal conseillé : 80 colonnes x 24 lignes minimum.

| Système | Commandes |
|---|---|
| Windows (MinGW) | double-clic sur `build.bat`, ou `mingw32-make` puis `plumes.exe` |
| Linux / macOS | `make` puis `./plumes` (ou `make run`) |
| Sans make | `gcc -std=c99 -Wall -Wextra -O2 -Iinclude src/*.c -o plumes` |

Sous Windows, utiliser l'invite de commandes, PowerShell ou Windows Terminal
(pas « Git Bash »). L'interface demande Windows 10 ou plus récent et une
police de console Unicode (Cascadia Mono ou Consolas, celles par défaut).

## 2. Jouer

**Menu principal**, dans l'ordre du cahier des charges. On choisit avec les
flèches et Entrée, ou directement avec les touches 1 à 6 :
1. Règles du jeu
2. Nouvelle partie (niveau 1)
3. Charger une partie
4. Mot de passe (accès direct à un niveau)
5. Scores
6. Quitter

| Touche (en jeu) | Action |
|---|---|
| Flèches `↑ ↓ ← →` | déplacer le héros d'une case (jamais en diagonale) |
| `C` ou `Espace` | casser le bloc cassable situé devant le héros |
| `P` | pause / reprise (balle, blocs et chronomètre figés) |
| `S` | sauvegarder : demande un nom de fichier puis revient au menu |
| `R` | recommencer le niveau (coûte une vie) |
| `Échap` | abandonner et revenir au menu |

Les flèches sont les seules touches de déplacement, car la lettre `S` est
réservée à la sauvegarde.

**Règles**
- 3 vies au départ. Une vie est perdue si la balle touche le héros, s'il
  marche sur un bloc piégé, ou si les 120 s sont écoulées. Le niveau
  recommence alors au début, avec 120 s.
- Le niveau est gagné quand les 4 oiseaux sont récupérés. Le jeu affiche le
  bilan et le **code d'accès du niveau suivant**, puis charge ce niveau.
- Score d'un niveau = **secondes restantes x 100**, et les scores des niveaux
  s'additionnent. Les 10 meilleurs scores sont gardés dans `scores.txt`.
- À 0 vie, un écran **Game Over** s'affiche, puis le jeu revient au menu.

## 3. Les éléments du plateau

| Chiffre (fichier) | Élément | Affichage | Comportement |
|---|---|---|---|
| 0 | case vide | `· ` | |
| 1 | bloc cassable | `▒▒` | infranchissable ; touche C pour le casser (ne libère rien) |
| 2 | bloc flèche | `◄►` | poussé une seule fois, il glisse tout seul jusqu'au premier obstacle ; il affiche alors sa direction `►►` `◄◄` `▲▲` `▼▼` |
| 3 | bloc piégé | `♣ ` | tue dès qu'on le touche |
| 4 | bloc invincible | `██` | mur indestructible |
| 5 | bloc clignotant | `◙◙` / `░░` | présent 2 s, absent 2 s ; traversable quand il est absent |
| 6 | bloc poussable | `▬▬` | se pousse d'une case, une seule fois ; ne sort pas du plateau ; grisé une fois poussé |
| 7 | héros | `☺ ` | position de départ |
| 8 | balle | `● ` | diagonale, vitesse fixe, rebondit sur les bords du plateau, traverse tous les blocs, tue au contact (2 au maximum) |
| 9 | oiseau | `♫ ` | à récupérer (4 par niveau) |

Une case du plateau fait deux colonnes à l'écran, pour paraître carrée.

## 4. Les niveaux

| Niveau | Nom | Nouveau bloc | Code d'accès |
|---|---|---|---|
| 1 | Premiers pas | invincible (4) et balle | `PLUME` |
| 2 | Pousse-pousse | poussable (6) | `POUSSE` |
| 3 | Casse-briques | cassable (1) | `MARTEAU` |
| 4 | Terrain miné | piège (3) | `MINES` |
| 5 | Mirages | clignotant (5) | `MIRAGE` |
| 6 | Le grand final | flèche (2), deux balles | `FINALE` |

Chaque niveau est un fichier texte `niveaux/niveauN.txt` : une ligne `nom=`
facultative, puis **10 lignes de 20 chiffres**. Les lignes qui commencent
par `;` sont des commentaires. Les codes d'accès sont dans
`niveaux/mots_de_passe.txt`, un par ligne, dans l'ordre des niveaux.
Pour ajouter un niveau, on crée `niveau7.txt` et on ajoute une 7e ligne au
fichier des codes. Aucune recompilation n'est nécessaire.

Au chargement, le jeu vérifie le niveau : taille exacte, chiffres valides,
un seul héros, 4 oiseaux, 2 balles au maximum, et un chemin vers chaque
oiseau qui ne passe ni par un mur ni par un piège (parcours en largeur).
Un niveau incorrect est refusé avec un message qui explique pourquoi.

## 5. Sauvegarde

Touche `S` en jeu. Le jeu demande un nom ; l'extension `.sav` est ajoutée
s'il n'y en a pas. La sauvegarde est un fichier texte lisible qui contient :
- le numéro du niveau, les vies, le score et le temps écoulé ;
- la position du héros et la position et la direction de chaque balle ;
- le plateau restant, avec les mêmes chiffres que les fichiers de niveaux ;
- l'état des blocs : déjà poussés, direction des flèches, flèches en cours
  de glissement, phase des blocs clignotants.

On reprend la partie avec « Charger une partie » en tapant le même nom.
Un fichier absent ou abîmé est refusé avec un message clair.

## 6. Correspondance avec le cahier des charges

| Demandé | Réalisé |
|---|---|
| Mode console, langage C | C99 standard, aucune bibliothèque graphique |
| Menu : règles, nouveau jeu, charger, mot de passe, scores, quitter | menu à 6 choix, dans cet ordre (`main.c`) |
| 3 vies, 120 s par niveau, temps écoulé = vie perdue et niveau recommencé | `config.h`, `jeu.c` |
| Plateau = matrice 2D en mémoire, 10 x 20 | `Niveau.cases[LIGNES][COLONNES]` (`niveau.h`) |
| Plateaux dans des fichiers texte, un chiffre par élément | `niveaux/niveauN.txt`, chiffres 0 à 9 du tableau de l'énoncé |
| Déplacement case par case, 4 directions, sans Entrée, collisions | flèches, `deplacer_heros()` |
| Balle diagonale, vitesse fixe, rebond sur les bords, traverse les blocs | `avancer_balles()` ; 2 balles au niveau 6 |
| Bloc poussable une seule fois, ne sort pas du niveau | `pousser_bloc()`, grille `deja_pousse` |
| Bloc flèche à déplacement automatique | `avancer_fleches()` |
| Bloc cassable (touche spéciale), bloc piégé, bloc invincible, bloc qui apparaît / disparaît | touche C, chiffres 3, 4, 5 |
| Victoire = 4 oiseaux, niveau suivant chargé avec son code affiché | `ecran_fin_niveau()` |
| Game Over puis retour au menu | `ecran_fin_partie()` |
| Timer représenté par des cases autour du terrain | cadre-chronomètre : 60 cases de 2 s |
| Score = temps restant x 100, cumulé | `jeu.c`, `POINTS_PAR_SECONDE` |
| Sauvegarde (touche S, nom de fichier, retour au menu) et chargement | `sauvegarde.c` |
| Mot de passe par niveau | `niveaux/mots_de_passe.txt`, `niveau_depuis_mot_de_passe()` |
| Pause : balle figée, héros immobile, timer arrêté | touche P : l'horloge du niveau ne tourne plus |
| Au moins un niveau par membre, difficulté croissante, un nouveau bloc par niveau | 6 niveaux, voir section 4 |
| Code modulaire et commenté (prototypes IN/OUT dans les .h) | 7 modules, voir section 7 |

Le cahier des charges n'impose pas la touche `R` (recommencer) ni le
menu aux flèches : ce sont des ajouts.

## 7. Organisation du code

```
include/config.h      toutes les constantes réglables (taille, vies, temps, vitesses)
src/main.c            menu principal, enchaînement des niveaux, saisies
src/jeu.c             boucle de jeu en temps réel : héros, balle, blocs, temps
src/niveau.c          chargement et validation des niveaux, mots de passe
src/sauvegarde.c      sauvegarde et chargement d'une partie
src/affichage.c       interface : plateau, cadre-chronomètre, menus, écrans
src/scores.c          meilleurs scores (scores.txt)
src/terminal.c        clavier, temps, couleurs : le seul fichier dépendant du système
niveaux/              niveau1.txt ... niveau6.txt, mots_de_passe.txt
```

**Boucle de jeu (`jeu.c`)** : toutes les 15 ms, le jeu lit les touches sans
bloquer. Il fait ensuite avancer l'horloge du niveau, puis la balle, les
flèches et les blocs clignotants dont l'intervalle est écoulé. Il teste
ensuite la victoire, les collisions et le temps. Enfin, il ne redessine
l'écran que si quelque chose a changé. Pendant la pause, l'horloge ne tourne
plus, donc tout est figé sans cas particulier.

**Portabilité (`terminal.c`)** : `conio.h` + API console sous Windows,
`termios` + `select()` sous Linux et macOS, derrière une interface unique.

## 8. Tests effectués

- Compilation sans aucun avertissement avec `-Wall -Wextra -pedantic
  -Wshadow -Wconversion` (MinGW-w64 gcc 16, Windows 11).
- Programme de test automatique (hors console) :
  - Les 6 niveaux sont chargés et validés.
  - Les 6 codes d'accès mènent au bon niveau, quelle que soit la casse.
  - Un solveur (parcours en largeur sur les états du plateau) prouve que
    les 4 oiseaux sont accessibles dans chaque niveau. Il détecte aussi un
    niveau rendu volontairement insoluble.
  - Chaque mécanique est testée une par une : mur, cassage, poussée unique,
    bord du plateau, glissement et arrêt d'une flèche, piège, bloc
    clignotant, oiseau, rebond de la balle dans un coin, collision.
  - Une partie sauvegardée puis rechargée retrouve exactement le même état.
- Chaque écran a été rendu hors console : aucune ligne ne dépasse 80
  colonnes, aucun écran ne dépasse 24 lignes.
- Le jeu n'a **pas encore été joué au clavier** dans une vraie console :
  à faire avant la soutenance.
#   s n o o p y _ g a m e  
 