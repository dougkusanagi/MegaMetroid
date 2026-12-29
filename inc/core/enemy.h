#ifndef MM_ENEMY_H
#define MM_ENEMY_H
/* Portable C: enemy instances, their behavior table and the shared physics. No SGDK here; the
   game layer owns sprites, palettes and animation (5.2). */
#include "world.h"

/* Pool size for one room; enter_room spawns up to this many and ignores extra room spawns. */
#define MM_ENEMY_MAX 16

/* Kinds index mm_enemy_defs. The Zoomer crawls along floors, walls and ceilings. */
enum {
    MM_ENEMY_WALKER, MM_ENEMY_ZOOMER, MM_ENEMY_SKREE, MM_ENEMY_RIPPER, MM_ENEMY_ALCOON, MM_ENEMY_WAVER,
    MM_ENEMY_MAW, MM_ENEMY_MELLOW, MM_ENEMY_RIO, MM_ENEMY_SCISER, MM_ENEMY_KIHUNTER,
    MM_ENEMY_ZEBBO, MM_ENEMY_KIND_COUNT,
    MM_ENEMY_TORIZO = MM_ENEMY_KIND_COUNT, /* Only for what it leaves: it has its own code, in torizo.h. */
    MM_DROP_TABLE_COUNT
};

/* Behaviors, health, damage, hitboxes, speeds and timings come from the original's enemy headers and
   from the public disassembly of its AI. They were not measured frame by frame in the emulator. */
#define MM_FREEZE_TICKS 400
/* A far enemy is looked at once every four ticks. The picture cannot reach it in between: it would have to move
   more than MM_VIEW_STEP px in a tick, and then all of them are looked at. */
#define MM_ENEMY_FAR 48
#define MM_VIEW_STEP 12

/* Behavior state shared by the enemies that need more than walking. */
enum {
    MM_ENEMY_STATE_IDLE, MM_ENEMY_STATE_PREPARE, MM_ENEMY_STATE_ATTACK, MM_ENEMY_STATE_BURROW
};
/* The Alcoon waits inside the ground, jumps out, walks and spits, and jumps back in. */
enum { MM_ALCOON_WAIT = MM_ENEMY_STATE_IDLE, MM_ALCOON_RISE, MM_ALCOON_FALL, MM_ALCOON_WALK, MM_ALCOON_SPIT, MM_ALCOON_HIDE };

/* Where the back of a crawler points, in the original's order: away from the surface it is on. */
enum { MM_BACK_RIGHT, MM_BACK_LEFT, MM_BACK_DOWN, MM_BACK_UP };
/* Spawn parameter of a crawler, both fields as in the original's room data: MM_BACK_* and a direction
   (0: vx negative, vy positive; 2: vx positive, vy negative; 1 and 3: both positive). One speed moves it
   along the surface and the other one pushes it against it. */
#define MM_CRAWL(back, direction) ((back) | (direction) << 2)
#define MM_CRAWL_FLOOR_RIGHT MM_CRAWL(MM_BACK_UP, 1)

#define MM_ENEMY_WALK_SPEED 128 /* The generic walker is ours; no room uses it. */
#define MM_CRAWL_SPEED 128 /* 0.5 px/tick. */
#define MM_CRAWL_TURNS 4 /* Corners in a row without finding a surface before it falls. */
#define MM_CRAWL_GRAVITY 128 /* 0.5 px/tick^2... */
#define MM_CRAWL_MAX_FALL 1024 /* ...up to 4 px/tick. */
/* Skree hangs until Samus is near its column, at any height below or above, then dives after her. */
#define MM_SKREE_SIGHT 48 /* Closer than this to its center, px. */
#define MM_SKREE_PREPARE_TICKS 24
#define MM_SKREE_DIVE_Y 6 /* px/tick down; it steers 1 px/tick toward Samus. */
#define MM_SKREE_BURROW_TICKS 21
#define MM_SKREE_CHIPS_AT 8 /* Ticks left in the ground when it throws its four chips; dying it throws them too. */
#define MM_CHIP_RADIUS 2
#define MM_CHIP_DAMAGE 4
#define MM_CHIP_GRAVITY 80 /* 0.3125 px/tick^2. */
#define MM_RIPPER_SPEED 256
#define MM_WAVER_SPEED 384 /* 1.5 px/tick across, up and down on a sine of 256 steps, 2 per tick. */
#define MM_WAVER_SPIN_TICKS 32
#define MM_ALCOON_SIGHT_X 80 /* It comes out when Samus is closer than this to its center... */
#define MM_ALCOON_SIGHT_Y 32 /* ...and to the height where it lands. */
#define MM_ALCOON_JUMP 3072 /* 12 px/tick up, slowing down 0.5 px/tick^2, through the ground. */
#define MM_ALCOON_HOP 1024 /* The jump that takes it back in. */
#define MM_ALCOON_GRAVITY 128
#define MM_ALCOON_RANGE 112 /* This far from where it came out, it goes back in. */
#define MM_ALCOON_STEP_TICKS 10 /* Four steps of 2 px in a cycle. */
#define MM_ALCOON_STEP 512
#define MM_ALCOON_SHOT_TICKS 48 /* Between one fireball and the next: ahead, up, down. */
#define MM_ALCOON_SPIT_TICKS 184
/* Yapping Maw: a plant that throws its head at Samus along an arc, holds her without hurting her and lets
   her go some time after the head is back. States: waiting, attacking and cooling down. */
enum { MM_MAW_WAIT = MM_ENEMY_STATE_IDLE, MM_MAW_ATTACK, MM_MAW_COOL };
#define MM_MAW_SEGMENTS 4
#define MM_MAW_SIGHT 112 /* Distance from its center to hers... */
#define MM_MAW_BLIND 32 /* ...closer than this it does nothing. */
#define MM_MAW_REACH 64
#define MM_MAW_COOL_TICKS 65
#define MM_MAW_REST_TICKS 48 /* After an attack it passes through her. */
/* Mellow: circles 16 ticks each way, through walls; with Samus near her column it dives to her height and comes back. */
enum { MM_MELLOW_CCW = MM_ENEMY_STATE_IDLE, MM_MELLOW_CW, MM_MELLOW_DIVE, MM_MELLOW_BACK };
#define MM_MELLOW_SIGHT 112
#define MM_MELLOW_PAUSE_TICKS 24 /* After it comes back. */
/* Rio: hangs until Samus is near, swoops down slowing to a stop, hovers toward her and rises back to the ceiling. */
enum { MM_RIO_WAIT = MM_ENEMY_STATE_IDLE, MM_RIO_SWOOP, MM_RIO_RISE, MM_RIO_HOVER, MM_RIO_LAND };
#define MM_RIO_SIGHT 160
#define MM_RIO_DIVE_VY 1408 /* 5.5 px/tick... */
#define MM_RIO_VX 384
#define MM_RIO_BRAKE 24 /* ...slowing down this much a tick. */
#define MM_RIO_LAND_TICKS 15
/* Kihunter: flies, swoops over Samus along half an ellipse and climbs back. With half its health gone it loses the
   wings, hops after her and spits acid when she is close. */
enum { MM_KIHUNTER_FLY = MM_ENEMY_STATE_IDLE, MM_KIHUNTER_SWOOP, MM_KIHUNTER_CLIMB, MM_KIHUNTER_FALL,
       MM_KIHUNTER_CROUCH, MM_KIHUNTER_HOP, MM_KIHUNTER_LAND, MM_KIHUNTER_SPIT };
#define MM_KIHUNTER_SIGHT 96
#define MM_KIHUNTER_WINGLESS 32 /* Health at which the wings come off. */
#define MM_KIHUNTER_RANGE 16 /* Flying, up and down around where it started. */
#define MM_KIHUNTER_SWOOP_ACCEL 32 /* Of the angle, 8.8 of 256 a turn, up to... */
#define MM_KIHUNTER_SWOOP_SPEED 512
#define MM_KIHUNTER_FALL_GRAVITY 224 /* 0.875 px/tick^2 */
#define MM_KIHUNTER_CROUCH_TICKS 31
#define MM_KIHUNTER_LAND_TICKS 47
#define MM_KIHUNTER_SPIT_AT 56 /* The drop leaves the mouth... */
#define MM_KIHUNTER_SPIT_TICKS 80 /* ...and it looks for Samus again. */
#define MM_WINGS_ARC_TICKS 18 /* Of each arc of the loose wings; they fall until one reaches the floor. */
#define MM_ACID_DAMAGE 20
#define MM_ACID_MOUTH_TICKS 14 /* It swells at the mouth, harmless, then flies. */
#define MM_ACID_SPEED 768
#define MM_ACID_GRAVITY 16
#define MM_ACID_MAX_FALL 512
#define MM_ACID_SPLASH_TICKS 48
#define MM_FIREBALL_MAX 8
#define MM_FIREBALL_RADIUS 4
#define MM_FIREBALL_DAMAGE 20
#define MM_FIREBALL_SPEED 1024 /* 4 px/tick, slowing down 0.25 px/tick^2 to 2 px/tick. */
#define MM_FIREBALL_MIN_SPEED 512
#define MM_FIREBALL_BRAKE 64
#define MM_FIREBALL_CLIMB 256 /* 1 px/tick up or down for the second and the third. */

typedef struct {
    int x, y; /* Q24.8 world position of the hitbox origin (its left/top pixel). */
    int vx, vy;
    MmRect hitbox; /* Half-open local pixel bounds, relative to x and y. */
    short kind;
    short health, damage; /* damage is the contact damage applied in 5.3. */
    short grounded, facing_left;
    short state, timer; /* Behavior state and its countdown, set by the enemy behavior. */
    short back, turns; /* Crawler: MM_BACK_* and the corners turned since it last touched a surface;
                        grounded means that surface was checked at the pixel it is on. */
    short angle; /* Waver: step of its wave, 0..255. */
    int home_x, home_y; /* Spawn position; the Alcoon returns to it. */
    short land_y; /* Alcoon: where its jump lands, in pixels; -1 until the first tick finds out. */
    int swing; /* Maw: 16.16 progress of the attack, up to 128. */
    short length, aim, step; /* Maw: half its reach, the angle of the attack (256 a turn,
                                counterclockwise from the right) and the index of its speed. */
    short holding, rest; /* Kihunter: lost its wings; tick of their fall, from 1, 0 when gone. Maw: has Samus; ticks in which it cannot catch her. Its back is where it looks, clockwise in eighths from up. */
    signed char joints[MM_MAW_SEGMENTS][2]; /* Maw: offsets of its segments from home, px. */
    short spit; /* Set for one tick by an Alcoon (1 ahead, 2 up, 3 down) or a Kihunter. */
    short age, frame; /* Ticks alive and the animation frame chosen by the game layer. */
    short active;
    short awake; /* Simulated this tick: on screen, or in the middle of an attack. The others touch nothing. */
    short frozen; /* Ticks left as a block of ice: still, harmless and solid. */
    short sink; /* Crawler: pixels its body is drawn and touched below its box, on a slope; above, on a ceiling. */
    short flat, flat_from, flat_to; /* Crawler: whether, and between which pixels, it is known to have a flat way. */
    short gap; /* Where sink is going, a pixel a tick. */
    short far; /* Asleep and MM_ENEMY_FAR px or more out of the picture: looked at only now and then. */
} MmEnemy;

/* What enemies throw, through Samus's shots: the Alcoon's fireball dies on her or on the first wall; a Skree's chip
   falls through the walls and dies on her or out of the picture. */
enum { MM_THROWN_FIRE, MM_THROWN_CHIP, MM_THROWN_ACID, MM_THROWN_SPLASH };
typedef struct {
    int x, y, vx, vy; /* Q24.8 center and velocity. */
    int active, age;
    short kind; /* MM_THROWN_* */
} MmFireball;

/* What enemies did in a tick that makes a sound. */
enum { MM_ENEMY_DIVED = 1, MM_ENEMY_BURROWED = 2, MM_ENEMY_BIT = 4, MM_ENEMY_ROSE = 8, MM_ENEMY_SPAT = 16, MM_ENEMY_SWOOPED = 32, MM_ENEMY_ACID = 64 };
#define MM_MAW_LOOP_TICKS 91 /* Its jaws: open 5, half 3, closed 80, half 3. */
#define MM_MAW_BITE_AGE 8

typedef struct MmEnemyPool {
    MmEnemy enemies[MM_ENEMY_MAX];
    int count;
    MmFireball fireballs[MM_FIREBALL_MAX];
    int maws; /* How many of them are Yapping Maws, dead ones included. */
    int flying; /* Active fireballs and chips at the last tick. */
    short events; /* MM_ENEMY_* of the last tick. */
    unsigned random;
    short view_x, view_y, turn; /* The picture of the last tick, and which of the far ones are looked at. */
    MmEnemy *awake[MM_ENEMY_MAX]; /* The ones simulated this tick, for what may touch them. */
    short awake_count;
} MmEnemyPool;

typedef void (*MmEnemyBehavior)(const MmWorld *world, const MmBody *player, MmEnemy *enemy);

typedef struct {
    MmEnemyBehavior behavior;
    int health, damage;
    MmRect hitbox;
    int speed; /* Q24.8 px/tick along the direction of travel. */
} MmEnemyDef;

extern const MmEnemyDef mm_enemy_defs[MM_ENEMY_KIND_COUNT];

void mm_enemy_pool_init(MmEnemyPool *pool);
/* Adds an enemy whose hitbox origin is at the room pixel (x, y). param is MM_CRAWL() for a crawler and
   nonzero for a flyer that starts to the right. Returns its index, or -1 when the pool is full or the
   kind is unknown. */
int mm_enemy_spawn(MmEnemyPool *pool, int kind, int x, int y, int param);
/* Runs one simulation tick for every active enemy. With a view (world pixels), enemies outside it stand
   still, as the original does with these ones off screen; an attack already started runs to its end. NULL simulates all of them. */
void mm_enemy_tick(const MmWorld *world, const MmBody *player, MmEnemyPool *pool, const MmRect *view);
/* The four chips of a Skree, from its centre. */
void mm_skree_chips(MmEnemyPool *pool, const MmEnemy *enemy);
MmRect mm_fireball_rect(const MmFireball *fireball);
/* Catches Samus with a maw that touches her and moves her with the one that has her, through open space
   only. Returns 1 while she is held. Call it after mm_enemy_tick. */
int mm_maw_hold(const MmWorld *world, MmBody *player, MmEnemyPool *pool);
/* World-space bounds of the enemy's hitbox, for contact and shot checks. */
MmRect mm_enemy_rect(const MmEnemy *enemy);
/* Takes damage from a shot; returns 1 if it dies. Ice freezes, and a blow that would kill an enemy
   that is not frozen yet only freezes it. */
int mm_enemy_hurt(MmEnemy *enemy, int damage, int ice);
#define MM_ZEBBO_RESPAWN 64 /* 86:ECA3, after the drop is gone. */
void mm_zebbo_respawn(MmEnemy *enemy);
/* What a shot (MM_SHOT_*) or a bomb takes from this enemy, as its table of the original scales it. */
int mm_enemy_damage(const MmEnemy *enemy, int shot, int damage);
#endif
