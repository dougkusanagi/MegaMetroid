#pragma once
#include <genesis.h>
#include "menu_art.h"

/* What the menus outside the game share: Zebes behind, a heading in a frame, the original's fonts and the missile that
   points at the choice. Call them with no game loaded. Texts are UTF-8, in capitals. */
#define MENU_FADE_FRAMES 12
#define MENU_CURSOR_WIDTH 16

/* Black, with the planes, the window and the sprites empty. */
void screen_open(void);
/* Leaves the planes and the window empty. Call it with the interrupts off. */
void screen_clear(void);
/* Fades out and leaves everything empty; the music stops too, unless it goes on in the next screen. */
void screen_close(bool keep_music);

/* Where the font goes in VRAM, for the texts that follow. */
void menu_load_font(u16 tile);
u16 menu_length(const char *text); /* In columns. */
/* The accents take the row above, and the cedilla the row below. */
void menu_text(const char *text, u16 x, u16 y, u16 palette);
void menu_text_big(const char *text, u16 x, u16 y, u16 palette); /* Two rows. */
void menu_text_centred(const char *text, u16 y, u16 palette);
void menu_tile(u16 font_tile, u16 x, u16 y);
void menu_clear(u16 row, u16 rows);

/* A whole screen: opens it, still black, with its heading. */
void menu_open(const char *heading);
void menu_show(void); /* Fades it in. */
void menu_cursor(s16 x, s16 y); /* In pixels. */
/* The helmet of a game: 0 looks aside, 2 to the front. */
void menu_helmet(u16 i, s16 x, s16 y, u16 look);
#define MENU_SHINES 5
void menu_shine(s16 x, s16 y, u16 step); /* On a visor; from MENU_SHINES on there is none. */
void menu_animate(void); /* Once a frame: it also sends the sprites. */
void menu_sound_move(void);
void menu_sound_choose(void);

/* A list of up to MENU_ITEMS choices, in the big font. */
#define MENU_ITEMS 3
typedef struct {
    const char *text[MENU_ITEMS];
    u16 count, selected, row;
} Menu;
/* One frame, given the buttons just pressed: up and down choose, START, A or C confirm. Returns the item, or -1. */
void menu_draw(const Menu *menu);
int menu_step(Menu *menu, u16 pressed);
