#pragma once
#include <genesis.h>

/* The opening of the title: a line of text before each of the three passes over the laboratory, and then the way back
   from the tank to the whole scene. Call it with the screen empty. */
void opening_open(void);
/* A frame of it. FALSE once it is over: the last screen is the scene of the title, in the palettes of the title, on the
   half of plane B that starts at column OPENING_COLUMN, and its tiles are from OPENING_LAST_TILE on. */
bool opening_step(void);
#define OPENING_COLUMN 32
#define OPENING_LAST_TILE (TILE_USER_INDEX + 560)
bool opening_music_over(void); /* It started and has ended: its loop comes next. */
