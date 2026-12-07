# PLUMES - compilation
#
#   make          compile le jeu
#   make run      compile puis lance le jeu
#   make clean    supprime l'exécutable
#
# Sous Windows (MinGW) : mingw32-make, ou simplement build.bat

CC      ?= gcc
CFLAGS  ?= -std=c99 -Wall -Wextra -pedantic -O2
SRC     := $(wildcard src/*.c)
ENTETES := $(wildcard include/*.h)

ifeq ($(OS),Windows_NT)
    EXE := plumes.exe
    RM  := del /Q
else
    EXE := plumes
    RM  := rm -f
endif

# L'exécutable dépend de tous les sources et en-têtes
$(EXE): $(SRC) $(ENTETES)
	$(CC) $(CFLAGS) -Iinclude $(SRC) -o $(EXE)

run: $(EXE)
	./$(EXE)

clean:
	$(RM) $(EXE)

.PHONY: run clean
