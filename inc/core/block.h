#ifndef MM_BLOCK_H
#define MM_BLOCK_H
/* Portable C: blocks of a room that a shot or a bomb destroys (6.6). A block is a wall of the collision map
   whose cells hold MM_TILE_BLOCK + its index; once broken it is open air until the room loads again. */
#include "world.h"
#include "projectile.h"

/* Same order as BLOCK_KINDS in scripts/export_rooms.py: what it takes to break one. */
enum { MM_BLOCK_SHOT, MM_BLOCK_BOMB, MM_BLOCK_MISSILE, MM_BLOCK_SUPER, MM_BLOCK_STATUE };

typedef struct { int kind; MmRect box; } MmBlock; /* World pixels. */

/* Anything breaks a shot block; the other kinds need their own weapon, and nothing breaks a statue: the game takes it away. */
int mm_block_breaks(int kind, int shot);
/* Breaks the first whole block from index `from` on that the box touches and the shot can break.
   Returns its index, or -1. Call again with index + 1 to break every block in a blast. */
int mm_block_hit(const MmBlock *blocks, int count, unsigned char *broken, int from, MmRect box, int shot);
#endif
