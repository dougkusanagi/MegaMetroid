#ifndef MM_DROP_H
#define MM_DROP_H
/* Portable C: what a dead enemy leaves (5.4). Chances, amounts, lifetime and reach are the original's: routine
   $86:F106 of the public disassembly and the tables in bank B4 of the ROM. */
#include "world.h"
#include "health.h"
#include "weapon.h"

#define MM_DROP_MAX 8
#define MM_DROP_LIFE_TICKS 400
#define MM_DROP_RADIUS 16 /* Samus takes it from this far, much more than its drawing. */
#define MM_DROP_LOW_ENERGY 30 /* Below it every drop is energy... */
#define MM_DROP_SAFE_ENERGY 50 /* ...until she is back to this much. */

/* In the order of the tables of chances, where MM_DROP_NOTHING sits between missiles and supers. */
enum { MM_DROP_ENERGY, MM_DROP_BIG_ENERGY, MM_DROP_MISSILE, MM_DROP_NOTHING, MM_DROP_SUPER, MM_DROP_KIND_COUNT };

typedef struct { short active, kind, x, y, life, respawn; } MmDrop; /* respawn: enemy slot or -1. */
typedef struct { MmDrop drops[MM_DROP_MAX]; short live, critical; } MmDropPool; /* live: how many; critical: only energy for now. */

void mm_drop_init(MmDropPool *pool);
/* What an enemy (MM_ENEMY_*) leaves, for a random number: only its low byte counts, from 1 to 255. What Samus is
   full of does not come, and its share goes to the rest. */
int mm_drop_roll(MmDropPool *pool, int enemy, int random, const MmHealth *health, const MmWeapon *weapon);
/* Leaves a drop at a point. Returns the slot, or -1 when full. */
int mm_drop_spawn(MmDropPool *pool, int kind, int x, int y);
/* Ages the drops by one tick and removes the expired ones. */
void mm_drop_tick(MmDropPool *pool);
/* Collects every drop near body. Returns the kinds taken, as bits 1 << MM_DROP_*. */
int mm_drop_collect(MmDropPool *pool, MmRect body, MmHealth *health, MmWeapon *weapon);
#endif
