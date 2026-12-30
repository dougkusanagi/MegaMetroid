#ifndef MM_EFFECT_H
#define MM_EFFECT_H
/* Portable C: short-lived drawings: the smoke of missiles, the explosions of missiles and enemies, and the water. */

#define MM_EFFECT_MAX 10
#define MM_EFFECT_FRAMES 9
#define MM_BIG_DEATH_STEP 8 /* A big enemy goes in a series of small explosions, one every 8 ticks... */
#define MM_BIG_DEATH_TICKS 40 /* ...five times. */
#define MM_DEATH_SOUND_AGE 15

/* A big death draws nothing itself: it only spawns explosions. */
enum { MM_EFFECT_NONE, MM_EFFECT_SMOKE, MM_EFFECT_EXPLOSION, MM_EFFECT_SUPER_EXPLOSION,
       MM_EFFECT_SPLASH, MM_EFFECT_STEP, MM_EFFECT_BUBBLES, MM_EFFECT_DUST, MM_EFFECT_DEATH, MM_EFFECT_BIG_DEATH };

typedef struct { short kind, x, y, age, enemy, respawn; } MmEffect; /* respawn: enemy slot or -1. x, y: its centre, and the
   surface of the water for a splash; a negative age has not started; enemy: MM_ENEMY_* of a death. */
typedef struct { MmEffect effects[MM_EFFECT_MAX]; short live; } MmEffects;

void mm_effects_init(MmEffects *pool);
/* Takes a free slot or, for anything but smoke, the oldest smoke. Returns the slot, or -1. */
int mm_effect_add(MmEffects *pool, int kind, int x, int y, int enemy);
/* Ages them a tick. Returns the slots of the deaths that ended, as bits 1 << slot: their data is still there. */
int mm_effects_tick(MmEffects *pool);
/* Drawing of its age: up to 3 for the smoke, the dust (the smoke, drawn 4 px higher each time) and the steps, 5 for the explosions, 7 for the bubbles and 8 for the splash. */
int mm_effect_frame(const MmEffect *effect);
#endif
