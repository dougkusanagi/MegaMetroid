#ifndef MM_WEAPON_H
#define MM_WEAPON_H
#include "world.h"
#include "projectile.h"

#define MM_BEAM_COUNT 3
#define MM_BEAM_SPEED (4 * MM_UNIT)
/* Original Power Beam tables: $0400 cardinal, $02AB per diagonal axis (Q8.8). */
#define MM_BEAM_DIAGONAL_SPEED 683
#define MM_BEAM_ACCEL 16
#define MM_BEAM_DAMAGE 20
#define MM_BEAM_COOLDOWN 15
#define MM_BEAM_REPEAT 25
#define MM_IMPACT_TICKS 10
/* Beam upgrades, combined freely. Damages and the charge time are the values known from the public
   disassembly, not measured here; the wave's width and period are our choice. */
enum { MM_BEAM_CHARGED = 1, MM_BEAM_ICE = 2, MM_BEAM_WAVE = 4 };
#define MM_CHARGE_TICKS 60
#define MM_CHARGED_FACTOR 3
#define MM_WAVE_TICKS 16 /* Length of mm_beam_point's table. */
/* Half-size of the box a beam checks against the world, and of the one it leaves on a cap. */
#define MM_BEAM_RADIUS 2

/* Selected shot. The original cycles Beam -> Missile -> Super with SELECT. */
enum { MM_WEAPON_BEAM, MM_WEAPON_MISSILE, MM_WEAPON_SUPER, MM_WEAPON_COUNT };
/* Every shot leaves along the aim at 1 px/tick per moving axis (original $0100). */
#define MM_SHOT_START_SPEED 256
/* Measured in the original: missile $0040 (cardinal) / $0036 (diagonal) plus the
   generic $0010 projectile acceleration, so 80 and 70 Q8.8. Supers use
   SuperMissileAccelerations alone: $0100 cardinal, $00B6 diagonal. */
#define MM_MISSILE_ACCEL 80
#define MM_MISSILE_DIAGONAL_ACCEL 70
#define MM_SUPER_ACCEL 256
#define MM_SUPER_DIAGONAL_ACCEL 182
#define MM_MISSILE_DAMAGE 100
#define MM_SUPER_DAMAGE 300
#define MM_MISSILE_COOLDOWN 10
#define MM_SUPER_COOLDOWN 20
/* Loadout of mm_weapon_init, handy for tests; a new game empties it (missiles come from tanks). */
#define MM_START_MISSILES 5
#define MM_START_SUPERS 0

typedef struct {
    short active;
    int x, y, vx, vy;
    short life, damage, kind; /* kind: MM_SHOT_*; life 0 = no timer. */
    short impact_ticks, impact_x, impact_y;
    short beam, age; /* MM_BEAM_* bits; ticks in flight, for the wave. */
} MmBeam;
typedef struct {
    MmBeam beams[MM_BEAM_COUNT];
    short selected; /* MM_WEAPON_* */
    short missiles, supers;
    short missiles_max, supers_max; /* Capacity; the HUD shows an icon once its capacity is above 0. */
    short cooldown, repeating, fired, fired_kind; /* fired_kind: MM_WEAPON_* */
    short upgrades; /* MM_BEAM_* bits Samus owns (mm_progress_apply); MM_BEAM_CHARGED: she can charge. */
    short charge; /* Ticks the shot has been held for, up to MM_CHARGE_TICKS. */
    short fired_beam; /* MM_BEAM_* bits of the shot of this tick. */
    short cycle_pending; /* A weapon change waits until no shot is on screen. */
} MmWeapon;

void mm_weapon_init(MmWeapon *weapon);
/* Requests the next usable weapon; an empty missile/super bin is skipped. */
void mm_weapon_cycle(MmWeapon *weapon);
/* Drops the shots in flight when a room loads; ammo and selection are kept. */
void mm_weapon_clear_shots(MmWeapon *weapon);
/* Fires along player->aim from the cannon tip, given in pixels from the body position
   (player_muzzle[] in player_anim.h for the pose on screen). */
void mm_weapon_tick(MmWeapon *weapon, const MmWorld *world, const MmBody *player,
                    MmInput input, MmCamera camera, int muzzle_x, int muzzle_y);
/* Where a shot is on screen and hits things, in pixels: the wave swings around its line of flight. */
void mm_beam_point(const MmBeam *beam, int *x, int *y);
#endif
