CC = gcc

CFLAGS = -std=c11 -Wall -Wextra -O2 $(shell pkg-config --cflags sdl2 SDL2_image) -MMD -MP
LDFLAGS = $(shell pkg-config --libs sdl2 SDL2_image) -lm

SRC = \
    src/main.c \
    src/entrainement.c \
    src/courbe.c \
    src/Game/game.c \
    src/Game/render.c \
    src/Game/input.c \
    src/IA/dqn.c \
    src/IA/environnement.c \
    src/IA/evaluation.c \
    src/IA/memoire_experiences.c \
    src/IA/reseau_neurones.c

OBJ = $(SRC:.c=.o)
DEP = $(OBJ:.o=.d)

all: breakout

breakout: $(OBJ)
	$(CC) $(OBJ) -o $@ $(LDFLAGS)

src/%.o: src/%.c
	$(CC) $(CFLAGS) -c $< -o $@

-include $(DEP)

clean:
	rm -f $(OBJ) $(DEP) breakout

.PHONY: all clean
