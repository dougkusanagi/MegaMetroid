#ifndef MM_BOMB_H
#define MM_BOMB_H
/* Portable C: the bombs the morph ball lays (7.3). None of these values was measured in the original
   on this project; the fuse, damage and jump speed are the ones known from its public disassembly. */
#include "world.h"

/* The original allows five; three keep the sprite tiles and the 16 sprites per line in budget. */
#define MM_BOMB_MAX 3
#define MM_BOMB_FUSE_TICKS 60
#define MM_BOMB_COOLDOWN 16 /* Our choice: between two bombs with the button pressed again. */
#define MM_BOMB_DAMAGE 30
#define MM_BOMB_RADIUS 16 /* Half-size of the blast box, from the middle of the bomb. */
#define MM_BOMB_BLAST_FRAMES 5
#define MM_BOMB_FRAME_TICKS 3
#define MM_BOMB_BLAST_TICKS (MM_BOMB_BLAST_FRAMES * MM_BOMB_FRAME_TICKS)

typedef struct { short x, y; short fuse, blast; } MmBomb; /* Middle, in pixels; fuse, then blast ticks left. */
typedef struct { MmBomb bombs[MM_BOMB_MAX]; int cooldown; int laid; } MmBombs; /* laid: this tick. */

void mm_bombs_init(MmBombs *bombs);
/* One tick: runs the fuses, throws a ball caught in a new blast upward and, when lay is set and the
   body is a ball, leaves a bomb where it is. */
void mm_bombs_tick(MmBombs *bombs, MmBody *body, int lay);
/* Whether the bomb went off on this tick: the only one on which it hits things. */
int mm_bomb_bursting(const MmBomb *bomb);
MmRect mm_bomb_rect(const MmBomb *bomb);
#endif
