#pragma once
#include <genesis.h>

/* The screens outside the game: the title and the end of the game (8.3). Call them with no game loaded. */
#define MENU_ITEMS 3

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
/* Black, with the planes empty and the font loaded. */
void screen_open(void);
void screen_text(const char *text, u16 row, u16 palette); /* In the middle of the row. Call it with the interrupts off. */
/* Leaves the planes and the window empty. Call it with the interrupts off. */
void screen_clear(void);
/* Fades out and leaves the planes empty. */
void screen_close(void);

/* The whole screen, until the player chooses. */
typedef enum { TITLE_CONTINUE, TITLE_NEW_GAME, TITLE_SOUND_TEST } TitleChoice;
TitleChoice title_screen(bool can_continue);
bool game_over_screen(bool can_continue); /* TRUE: try again; FALSE: back to the title. */
