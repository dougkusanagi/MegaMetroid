#pragma once
#include "menu.h"

/* The title and the end of the game (8.3). Call them with no game loaded. */

/* Starts the title: from the opening of the original, or straight from the scene, which fades in. */
void title_open(bool from_start);
/* A frame of it: also moves the scene, so it goes on being called. Returns TRUE once the opening is over. */
bool title_step(void);
void title_skip(void); /* To the end of the opening. */
void game_over_open(Menu *menu, bool can_continue);

/* The whole screen, until the player goes on. */
void title_screen(bool from_start);
bool game_over_screen(bool can_continue); /* TRUE: try again; FALSE: back to the title. */
