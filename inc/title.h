#pragma once
#include <genesis.h>

/* The screens outside the game: the title and the end of the game (8.3). Call them with no game loaded. */
#define MENU_ITEMS 2

typedef struct {
    const char *text[MENU_ITEMS];
    u16 count, selected, row;
} Menu;

/* Draw the screen and fade it in. can_continue: there is a saved game. The menu of the title comes after its
   opening, a title_step a frame. */
void title_open(Menu *menu, bool can_continue);
bool title_step(const Menu *menu); /* Also moves the scene, so it goes on being called. Returns TRUE once the menu is there. */
void game_over_open(Menu *menu, bool can_continue);
/* One frame of the menu, given the buttons just pressed: up and down choose, START, A or C confirm.
   Returns the item confirmed, or -1. */
int menu_step(Menu *menu, u16 pressed);
/* Leaves the planes and the window empty. Call it with the interrupts off. */
void screen_clear(void);
/* Fades out and leaves the planes empty. */
void screen_close(void);

/* The whole screen, until the player chooses. */
bool title_screen(bool can_continue); /* TRUE: go on from the save; FALSE: new game. */
bool game_over_screen(bool can_continue); /* TRUE: try again; FALSE: back to the title. */
