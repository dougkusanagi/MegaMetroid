#ifndef MM_TORIZO_H
#define MM_TORIZO_H
/* Portable C: the Bomb Torizo of room 9804, from the original's code in bank AA. The statue holds the bombs; once
   Samus has them it falls to pieces, and the Torizo under it wakes up. Its drawings, their times and what each does
   are the original's lists (torizo_data.h); it faces left in them, and the port mirrors them for the other side. */
#include "world.h"
#include "effect.h"
#include "torizo_data.h"

#define MM_TORIZO_HEALTH 800
#define MM_TORIZO_BELLY_HEALTH 350 /* Below it its belly opens... */
#define MM_TORIZO_HEADLESS_HEALTH 100 /* ...and below this it loses its head: it only runs and claws. */
#define MM_TORIZO_DAMAGE 8
#define MM_TORIZO_WAVE_DAMAGE 10
#define MM_TORIZO_RADIUS_X 18
#define MM_TORIZO_RADIUS_Y 48
#define MM_TORIZO_START_X 219
#define MM_TORIZO_START_Y 179
#define MM_TORIZO_FLASH_TICKS 12 /* After a hit: until it ends nothing else hurts it. */
#define MM_TORIZO_SHAKE_TICKS 32
#define MM_TORIZO_STONES 8
#define MM_TORIZO_SHOT_MAX 12
#define MM_TORIZO_PRIZES 16 /* Two rounds: the port holds 8 at a time. */
#define MM_TORIZO_DRIP_MAX 10

enum { MM_TORIZO_ABSENT, MM_TORIZO_STATUE, MM_TORIZO_CRUMBLING, MM_TORIZO_EYE, MM_TORIZO_RISING, MM_TORIZO_FIGHTING,
       MM_TORIZO_EXPLODING, MM_TORIZO_BLINKING, MM_TORIZO_GONE, MM_TORIZO_BEATEN };
/* What a tick tells the game. */
enum { MM_TORIZO_SOUND_THUD = 1, MM_TORIZO_SOUND_CRY = 2, MM_TORIZO_SOUND_WAVE = 4, MM_TORIZO_SOUND_BLAST = 8,
       MM_TORIZO_SHAKES = 16, MM_TORIZO_STATUE_FALLS = 32, MM_TORIZO_PRIZE = 64, MM_TORIZO_WON = 128 };
enum { MM_TORIZO_ORB = 1, MM_TORIZO_CRESCENT, MM_TORIZO_BLOW }; /* A blow is the claw: its explosion is an effect. */

typedef struct { short kind, age, vx, vy; int x, y; } MmTorizoShot; /* kind 0: free. x, y and speeds in MM_UNIT. */

typedef struct { short age, splash, vx, vy; int x, y; } MmTorizoDrip; /* age 0: free. splash: ticks on the floor. */

typedef struct {
    short state, ticks; /* ticks: in the state. */
    int x, y; /* Centre, in MM_UNIT. */
    short vx, vy;
    short facing_left, health, flash;
    short hold; /* Ticks left still, while its belly or its head blows up. */
    short turn; /* Ticks left before it turns to Samus. */
    unsigned char list, step, resume_list, resume_step, frame, belly, headless;
    short step_ticks;
    short fade; /* Step of mm_torizo_fade. */
    unsigned short patches; /* Bits 1 << MM_TORIZO_PATCH_* whose tiles the game has yet to send; it clears them. */
    unsigned short random;
    MmTorizoShot shots[MM_TORIZO_SHOT_MAX];
    short flying;
    MmTorizoDrip drips[MM_TORIZO_DRIP_MAX]; /* From its open belly: only a drawing. */
    short dripping;
    short prizes; /* Left to give: the game adds one back when it has no place for it. */
    short prize_x, prize_y; /* Of MM_TORIZO_PRIZE. */
} MmTorizo;

void mm_torizo_init(MmTorizo *t, int present);
/* Samus has taken the bombs. */
void mm_torizo_wake(MmTorizo *t);
/* target: x of Samus's centre, in pixels. Returns the MM_TORIZO_* above. */
int mm_torizo_tick(MmTorizo *t, const MmWorld *world, int target, int missiles, MmEffects *effects);
/* Whether it can be seen, and whether it can hurt and be hurt. */
int mm_torizo_shown(const MmTorizo *t);
int mm_torizo_touches(const MmTorizo *t, const MmRect *box);
/* A hit of a beam or a missile. Returns 0 if it does nothing for now. */
int mm_torizo_hurt(MmTorizo *t, int damage);
/* First thing in the air that touches the box, or -1. Shots only find the orbs. */
int mm_torizo_shot_at(const MmTorizo *t, const MmRect *box, int orbs_only);
void mm_torizo_shot_end(MmTorizo *t, int shot);
/* Tile of a drip, from MM_TORIZO_DRIP_TILE. */
int mm_torizo_drip_look(const MmTorizoDrip *drip);
/* Place of the corner of a falling piece of the statue. Returns 0 when it cannot be seen. */
int mm_torizo_stone(const MmTorizo *t, int stone, short *x, short *y);
/* MM_TORIZO_LOOK_* of a shot, or -1. */
int mm_torizo_look(const MmTorizoShot *shot);
#endif
