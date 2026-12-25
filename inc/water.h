#pragma once
#include <genesis.h>

/* Rooms with water: PAL0 changes at the line of the surface, for the original adds the water to the rock. And the
   fades of the game, which the ones of SGDK cannot do with two palettes on the screen; in dry rooms they are SGDK's. */

/* From now on PAL0 is `dry` above the line and tinted below; `black` starts it dark, for a fade in. */
void water_open(const u16 *dry, bool black);
void water_close(void);
/* While another screen is up: gives PAL0 back to it. The colors return black, for a fade in. */
void water_hold(bool held);
/* First line of the screen under water; 224 or more for none. Takes effect on the next frame. */
void water_line(s16 line);
/* Replaces PAL0 in colors read from the VDP, where it may be the tinted one. */
void water_dry(u16 *colors);

void fade_in(const u16 *colors, u16 frames);
void fade_out(u16 frames);
void fade_to(const u16 *colors, u16 frames); /* The water goes too. */
