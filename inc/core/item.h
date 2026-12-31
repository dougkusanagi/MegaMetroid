#ifndef MM_ITEM_H
#define MM_ITEM_H
/* Portable C: tanks and upgrades placed in the rooms, and what Samus has already collected (7.2, 7.3). */
#include "world.h"
#include "health.h"
#include "weapon.h"

/* Same order as ITEM_KINDS in scripts/export_rooms.py and ITEMS in scripts/build_item_sprite.py. */
enum {
    MM_ITEM_ENERGY_TANK, MM_ITEM_MISSILE_TANK, MM_ITEM_SUPER_TANK,
    MM_ITEM_MORPH_BALL, MM_ITEM_BOMBS, MM_ITEM_HIGH_JUMP, MM_ITEM_VARIA,
    MM_ITEM_CHARGE, MM_ITEM_ICE, MM_ITEM_WAVE, MM_ITEM_SPACE_JUMP, MM_ITEM_SCREW_ATTACK,
    MM_ITEM_COUNT
};

#define MM_ITEM_SIZE 16
#define MM_CRATERIA_MAP 0x8000u /* Permanent progress in abilities, never toggled. */
#define MM_ITEM_FLAGS 32 /* Items of the whole game: one bit each in MmProgress.collected. */
#define MM_TANK_MISSILES 5
#define MM_TANK_SUPERS 5

/* Everything a save file must remember about items. Abilities are bits 1 << MM_ITEM_*. */
typedef struct {
    unsigned long collected;
    unsigned short abilities;
    unsigned short unequipped; /* Abilities turned off in the equipment screen. */
    unsigned short doors; /* Coloured doors opened: blue from then on. The numbers are in src/game.c. */
} MmProgress;

typedef struct { int kind, flag, x, y; } MmItem; /* x, y: top-left pixel. */

void mm_progress_init(MmProgress *progress);
int mm_item_collected(const MmProgress *progress, int flag);
int mm_has(const MmProgress *progress, int kind); /* Has the ability, and it is on. */
int mm_owned(const MmProgress *progress, int kind); /* Has it, on or off. */
void mm_toggle(MmProgress *progress, int kind); /* Only what she has changes. */
/* Gives the item once: marks its flag, then raises the capacity (tanks also refill) or adds the
   ability. Returns 0 if it had already been collected. */
int mm_item_collect(MmProgress *progress, const MmItem *item, MmHealth *health, MmWeapon *weapon);
/* Hands the body and the weapon what the upgrades change: morphing, the jump speeds and the beam. */
void mm_progress_apply(const MmProgress *progress, MmBody *body, MmWeapon *weapon);
/* The Varia halves the damage taken; what is left is at least 1. */
int mm_damage_taken(const MmProgress *progress, int damage);
int mm_item_touched(const MmItem *item, MmRect body);
#endif
