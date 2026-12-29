#pragma once
#include "menu.h"

/* The title and the end of the game (8.3). Call them with no game loaded. */

/* Draws the title and starts to fade it in. */
void title_open(void);
/* A frame of it: also moves the scene, so it goes on being called. Returns TRUE once the opening is over. */
bool title_step(void);
void game_over_open(Menu *menu, bool can_continue);

/* The whole screen, until the player goes on. */
void title_screen(void);
bool game_over_screen(bool can_continue); /* TRUE: try again; FALSE: back to the title. */
