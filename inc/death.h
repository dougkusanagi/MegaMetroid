#pragma once
#include "game.h"

/* The end of Samus: everything but her goes dark, she flashes and the armour breaks up as the picture turns white. */
typedef struct {
    const Palette *const *glow; /* Of the suit she wears. */
    const u16 *colors;
    Sprite *body, *pieces;
    u16 frame, step, left; /* step: of the explosion; left: frames until the next one. */
    u16 white; /* Frames of white backdrop so far. */
} Death;

/* Darkens the room and closes the game (as game_end), leaving Samus alone on a black screen. */
void death_open(Death *death, Game *game);
bool death_step(Death *death); /* A frame. Returns TRUE after the last one. */
void death_close(Death *death); /* Fades out and gives back the sprites. The music plays on to its end. */
void death_screen(Game *game); /* All of it. */
