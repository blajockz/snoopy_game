CC      ?= gcc
CFLAGS  ?= -std=c99 -Wall -Wextra -pedantic -O2
SRC     := $(wildcard src/*.c)
ENTETES := $(wildcard include/*.h)

ifeq ($(OS),Windows_NT)
    EXE := snoopy.exe
    RM  := del /Q
else
    EXE := snoopy
    RM  := rm -f
endif

$(EXE): $(SRC) $(ENTETES)
	$(CC) $(CFLAGS) -Iinclude $(SRC) -o $(EXE)

run: $(EXE)
	./$(EXE)

clean:
	$(RM) $(EXE)

.PHONY: run clean
