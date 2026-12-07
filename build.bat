@echo off
rem PLUMES - compilation sous Windows avec MinGW (gcc doit etre dans le PATH)
gcc -std=c99 -Wall -Wextra -O2 -Iinclude src\main.c src\jeu.c src\niveau.c src\sauvegarde.c src\affichage.c src\scores.c src\terminal.c -o plumes.exe
if errorlevel 1 (
    echo.
    echo Echec de la compilation.
    pause
    exit /b 1
)
echo Compilation reussie. Lancement du jeu...
.\plumes.exe
