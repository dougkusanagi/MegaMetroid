#pragma once
#include "game.h"

/* The map and the equipment, over the whole screen but the status bar. They are drawn on the window, so the room
   stays as it is behind them: only the tiles they borrow from it and the colors have to come back. */
enum { PAUSE_MAP, PAUSE_EQUIPMENT };
#define PAUSE_SPRITES 15 /* The brackets, the two halves of the ship and of each arrow, and the lit button. */
enum { PAUSE_KEY_NONE, PAUSE_KEY_LEFT, PAUSE_KEY_RIGHT, PAUSE_KEY_START };

typedef struct {
    u16 screen, frame;
    u16 ticks; /* Of the arrows' colors. */
    s16 left, top; /* Map cell on the corner of the map. */
    s16 first_column, last_column, first_row, last_row; /* What she has explored. */
    u16 item; /* Selected in the equipment screen. */
    u16 lit, lit_frames; /* The button just pressed, and for how long it still glows. */
    bool turning; /* To the other screen, when the button goes out. */
    u16 colors[64]; /* Of the room. */
    VDPSprite sprites[PAUSE_SPRITES]; /* Of the room too: the first of its list. */
} Pause;

void pause_open(Pause *pause, Game *game);
/* One frame, given the buttons down and the ones just pressed; TRUE when the player leaves. */
bool pause_step(Pause *pause, Game *game, u16 held, u16 pressed);
void pause_close(Pause *pause, Game *game);

void pause_screen(Game *game); /* All of it, until the player leaves. */
