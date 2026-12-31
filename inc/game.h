#pragma once
#include <genesis.h>
#include "map.h"
#include "core/doorlock.h"
#include "core/weapon.h"
#include "core/hud.h"
#include "core/health.h"
#include "core/drop.h"
#include "core/effect.h"
#include "core/enemy.h"
#include "core/torizo.h"
#include "core/watcher.h"
#include "core/ship.h"
#include "core/item.h"
#include "core/bomb.h"
#include "core/worldmap.h"
#include "core/save.h"

/* More than any current room; the exporter refuses rooms that would overflow these tables. */
#define MM_ROOM_MAX_DOORS 8
#define MM_ROOM_MAX_ITEMS 12
#define MM_ITEM_FRAME_TICKS 8 /* The two pickup frames alternate; period not measured. */
/* Frames keep the enemy's centre where the original's spritemaps have it; these are the distances from
   the frame's corner to the hitbox's. Frame periods come from the original's instruction lists. */
#define ZOOMER_FRAME_COUNT 5
#define ZOOMER_FRAME_TICKS 3
#define ZOOMER_DRAW_X 4
#define ZOOMER_DRAW_Y 4
/* Frames 0, 2, 3, 4 turn the Skree around while it hangs and, faster, while it dives; 1 is the wind-up. */
#define SKREE_FRAME_COUNT 5
#define SKREE_FRAME_TICKS 10
#define SKREE_ATTACK_FRAME_TICKS 2
#define SKREE_DRAW_X 4
#define SKREE_DRAW_Y 0
#define RIPPER_FRAME_COUNT 3
#define RIPPER_LOOP_TICKS 30 /* A 8, B 7, A 8, C 7. */
#define RIPPER_DRAW_X 4
#define RIPPER_DRAW_Y 4
/* Frame 2 is the closed Waver; its spin shows 3, 4, 0, 1. */
#define WAVER_FRAME_COUNT 5
#define WAVER_SPIN_FRAME_TICKS 8
#define WAVER_DRAW_X 8
#define WAVER_DRAW_Y 4
/* Alcoon: four steps, wing back, mouth opening, about to spit, just spat, looking up. */
#define ALCOON_FRAME_COUNT 9
#define ALCOON_DRAW_X 12
#define ALCOON_DRAW_Y 4
#define FIREBALL_FRAME_TICKS 3
#define MM_ITEM_PAUSE_TICKS 360 /* How long an item stops the game, as in the original. */
/* Yapping Maw: open, half open and closed pincers facing up, up and right, and right; flips do the rest. */
#define MAW_FRAME_COUNT 9
#define MAW_DRAW 8
#define MAW_ROOM_MAX 4
#define MAW_PARTS (MM_MAW_SEGMENTS + 1) /* Its segments and its base. */
/* Mellow: four wing beats. Rio: two wing positions for each of four poses of its feet. Sciser: three steps.
   Kihunter: flying, swooping, hopping and spitting. */
#define MELLOW_FRAME_TICKS 2
#define MELLOW_DRAW_X 0
#define MELLOW_DRAW_Y 4
#define RIO_DRAW_X 0
#define RIO_DRAW_Y 9
#define SCISER_FRAME_COUNT 4
#define SCISER_FRAME_TICKS 8
#define SCISER_DRAW 8
#define KIHUNTER_DRAW_X 24
#define KIHUNTER_DRAW_Y 6
#define KIHUNTER_WINGS_DRAW_X 16
#define KIHUNTER_WINGS_DRAW_Y 10
#define KIHUNTER_LOOSE_DRAW_X 8 /* Fallen off, they have a smaller drawing. */
#define KIHUNTER_LOOSE_DRAW_Y (-10)
#define KIHUNTER_ROOM_MAX 2

#define MM_FACE_MAX 6 /* Of a room. */

/* What happened in a tick that makes a sound (Game.sounds). */
enum {
    MM_SOUND_DOOR = 1, MM_SOUND_HURT = 2, MM_SOUND_ENEMY_HURT = 4, MM_SOUND_ENEMY_DEATH = 8,
    MM_SOUND_ENERGY = 16, MM_SOUND_AMMO = 32, MM_SOUND_ITEM = 64,
    MM_SOUND_BOMB_LAID = 128, MM_SOUND_BLAST = 256, MM_SOUND_BLOCK = 512, MM_SOUND_CHARGE = 1024,
    MM_SOUND_WATER_IN = 2048, MM_SOUND_WATER_OUT = 4096, MM_SOUND_BUBBLES = 8192,
    MM_SOUND_ENEMIES = 16384, /* The first of the seven MM_ENEMY_* of core/enemy.h, in their order. */
    MM_SOUND_SAVE = 1 << 21, MM_SOUND_TORIZO_CRY = 1 << 22, MM_SOUND_TORIZO_STEP = 1 << 23, MM_SOUND_TORIZO_WAVE = 1 << 24,
    MM_SOUND_EYE_OFF = 1 << 25
};

/* Samus on the platform of an elevator: on her way out of the room, or in. */
enum { MM_RIDE_NONE, MM_RIDE_LEAVING, MM_RIDE_ARRIVING };
#define MM_RIDE_SPEED (3 * MM_UNIT / 2) /* A tick, as in the original. */
#define MM_FROM_ELEVATOR (-2) /* For game_change_room: she comes in on the platform. */

typedef struct {
    const room_def *room;
    u16 room_index;
    MmWorld world;
    MmBody player;
    MmCamera camera;
    bool shaft_open;
    bool statue_scroll;
    u16 ride; /* MM_RIDE_*. */
    int platform_y; /* Of the feet of whoever stands on the platform, in MM_UNIT. */
    bool front; /* Samus faces the player, after a ride or at a save station, until the next button. */
    Sprite *platform_sprite; /* NULL in a room without an elevator. */
    MmInputState input;
    Map *foreground, *background; /* background is NULL in a room with a sky or water. */
    s16 sky_row; /* First row of the sky, or of the water, in the plane; -1 before drawing the background. */
    u16 sky_drift[5]; /* Of each speed, in 1/256 px; the whole sky is 256 px wide. */
    u16 wave_ticks, wave_phase; /* Of the water: ticks into the step, and lines the wave has gone down. */
    u16 lightning; /* Ticks into its cycle. */
    s16 rain_speed; /* Sideways, picked when she enters the room. */
    u16 rain_x, rain_y, rain_frame, rain_ticks; /* Of the whole pattern; ticks left of its frame. */
    Sprite *sprite;
    MmWeapon weapon;
    Sprite *beam_sprites[MM_BEAM_COUNT];
    MmBombs bombs;
    u8 broken_blocks[MM_BLOCK_MAX]; /* Of the room; world.broken points here. */
    Sprite *bomb_sprites[MM_BOMB_MAX];
    const u16 *suit_colors; /* What PAL2 holds: the suit, or a step of one of its glows. */
    u16 screw_step; /* Step of the screw attack's glow. */
    const u16 *shot_colors; /* What PAL3 holds: the palette of the missiles or of the beam in use. */
    Sprite *charge_sprite; /* Glow at the cannon while a shot charges. */
    const char *door_prompt; /* Text on the HUD message row while Samus is at a door; NULL otherwise. */
    u16 door_prompt_ticks; /* Transient notice: 120 rendered frames, rearmed after leaving. */
    MmDropPool drops; /* Energy and ammo from dead enemies (5.4). */
    MmEffects effects; /* Smoke and explosions. */
    MmHealth health; /* Energy, tanks and hit invulnerability (5.3); damage sources come with the enemies (5.2). */
    bool held; /* By a Yapping Maw. */
    MmEnemyPool enemies; /* Simulated enemies; art and animation arrive in 5.2. */
    MmTorizo torizo; /* The boss of ROOM_CRATERIA_15; absent in the others. */
    MmGlow glow; /* Of the stone faces, once she has the Morph Ball. */
    MmFace faces[MM_FACE_MAX];
    u16 face_count;
    MmEye eye; /* Of ROOM_BRINSTAR_1. */
    Sprite *face_sprites[MM_FACE_MAX], *glow_sprites[MM_FACE_MAX]; /* NULL off screen, or if they are part of the wall. */
    Sprite *eye_sprites[2], *eye_beam; /* The ball and its pupil; its light. */
    MmShip ship; /* Samus in and out of it. */
    Sprite *hatch_sprite; /* NULL unless it moves. */
    bool sealed; /* It keeps the doors shut, and grey, until it dies. */
    bool unsealed; /* It has died: the door blinks until she leaves. */
    u16 torizo_colors, door_colors; /* What PAL0 and PAL1 show of them. */
    Sprite *drop_sprites[MM_DROP_MAX]; /* NULL while the slot is free or off screen. */
    Sprite *effect_sprites[MM_EFFECT_MAX]; /* The same. */
    s16 drops_shown, effects_shown; /* How many there were in the last frame. */
    MmProgress progress; /* Collected items and abilities; lasts until a new game. */
    Sprite *item_sprites[MM_ROOM_MAX_ITEMS]; /* NULL for collected items and empty slots. */
    const char *item_message; /* Name of the item just collected, shown on the message row. */
    u16 item_message_ticks;
    Sprite *enemy_sprites[MM_ENEMY_MAX]; /* NULL for enemies without art yet. */
    Sprite *maw_sprites[MAW_ROOM_MAX * MAW_PARTS]; /* Bodies of the maws, in room order; NULL off screen. */
    Sprite *wing_sprites[KIHUNTER_ROOM_MAX]; /* Wings of the Kihunters, on them or falling, in room order. */
    Sprite *fireball_sprites[MM_FIREBALL_MAX]; /* NULL while the slot is free. */
    u8 hud_cells[MM_HUD_ICON_ROWS][MM_HUD_COLUMNS]; /* Status bar tiles on the window, redrawn when they change. */
    MmHudState hud_state; /* The state hud_cells was built from; a frame with the same state skips the rebuild. */
    u8 explored[MM_MAP_AREAS][MM_MAP_BYTES]; /* Map cells Samus has been to; lasts until a new game. */
    u16 area; /* MM_MAP_*: the region she is in. */
    const MmWorldNode *map_node; /* The room on the region map; NULL if it is not there. */
    int map_column, map_row; /* Cell on the mini-map's centre. */
    bool map_blink;
    u16 hud_wait; /* Frames the status bar has been left for later. */
    u16 hud_tile; /* VRAM index of the first status bar tile, just below the sprite tiles. */
    Sprite *door_sprites[MM_ROOM_MAX_DOORS]; /* Full transparent door art; NULL for doors the room does not have. */
    MmDoorLock door_locks[MM_ROOM_MAX_DOORS];
    MmRect door_caps[MM_ROOM_MAX_DOORS]; /* Cap of every door, open or not; for beam hits. */
    MmRect door_solids[MM_ROOM_MAX_DOORS + MM_ENEMY_MAX]; /* Caps near the picture that still block, then frozen enemies; world.solids points here. */
    int door_solid_count; /* The caps alone. */
    s16 arrival_door; /* Close only the entrance, once the player clears its cap. */
    u16 door_lock_count;
    u8 lock_colors[MM_ROOM_MAX_DOORS]; /* ROOM_DOOR_*: blue once a coloured door has been opened. */
    bool locked; /* One of them is not blue. */
    const u16 *lock_shown; /* Its colors on screen; NULL before the fade of the room. */
    u16 animation;
    u16 spin_frame; /* Spin strip frame, driven from render() so a facing flip does not restart it (B8). */
    u16 spin_ticks; /* Render ticks in the current spin frame. */
    bool spin_turned; /* It has just started over: under water, that is when it sounds. */
    u16 drawn_animation, drawn_frame; /* The last drawing on a timer, to make each new one last longer under water. */
    u32 sounds; /* MM_SOUND_* of the last tick. */
    u16 item_pause; /* Ticks left with the game still, while the fanfare of an item plays. */
    u16 shake; /* Ticks left of the super missile screen shake (original $93:8128). */
    bool alarm; /* The low energy alarm is looping on Samus's channel. */
    u32 music_start; /* frame at which the music last started. */
    bool spin_silenced; /* Another sound took the spin loop's channel; the loop returns after it. */
    u16 music; /* MUSIC_*: the track of the room, asked for in music_start. */
    bool music_looping; /* Its opening, if any, has ended and its body is playing. */
    u16 pal_phase;
    bool over; /* Samus died: the caller ends the game. */
    u32 frame; /* 60 Hz simulation ticks since game_init, same on NTSC and PAL. */
    u32 seconds; /* Played before that, from the save. */
} Game;

bool game_init(Game *game, u16 room_index); /* A new game, at the room's entrance. */
bool game_new(Game *game); /* The same as the player sees it: she comes out of the ship. */
bool game_continue(Game *game, const MmSave *save); /* A saved game, at the station it was saved at. */
/* Fades out and gives back the maps, the sprites and the sound, so another screen can open. */
void game_end(Game *game);
void game_close(Game *game); /* The same, without the fade and with the music still on. */
/* The room's two tilesets fit in the user VRAM, below the status bar, sprite tiles and font. */
/* Tiles a room can have, up to the ones of the status bar. */
u16 game_room_tiles(void);
bool game_room_fits_vram(const room_def *room);
/* Fades out, swaps the room's tiles, maps, palettes and collision, puts Samus at spawn (the
   room's pixel coordinates, as for room_def.player_initial_pos) and fades in. Samus keeps her
   facing. Doors start shut, except the one paired with from_door (a door index of the room
   being left, or -1): walking into a room leaves the door behind Samus open. Returns FALSE,
   with the old room already released, only if the new maps do not fit. */
bool game_map_revealed(const Game *game); /* The station of the region has shown its map. */
bool game_change_room(Game *game, u16 room_index, Vect2D_s16 spawn, int from_door);
extern const char *const game_item_names[MM_ITEM_COUNT];
/* For a screen that covers the room with the window: silences the effects, and later gives back the first tiles
   of the room, the window and, in colors, the palettes of a suit and a beam that may have changed. */
void game_pause(Game *game);
void game_resume(Game *game, u16 *colors, u16 tiles);
void game_music(Game *game); /* Once a frame, or the intro does not lead to the loop. */
/* One video frame: read input, simulate (1 tick, or 2 every fifth PAL frame), draw. */
void game_frame(Game *game);

/* Input injection supports deterministic replays on the real target. */
void game_update(Game *game, MmInput input);
