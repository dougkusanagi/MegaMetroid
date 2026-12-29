#pragma once
#include <genesis.h>
#include "core/world.h"
#include "core/item.h"
#include "core/block.h"

#define ROOM_NO_CONNECTION 0xFFFF
#define ROOM_NO_LINK 0xFFFF

typedef struct {
    u16 kind;
    Vect2D_s16 position; /* Origin of the hitbox. */
    u16 param; /* See mm_enemy_spawn. */
} RoomEnemySpawn;

typedef enum {
    ROOM_DOOR_BLUE,
    ROOM_DOOR_RED,
    ROOM_DOOR_GREEN
} RoomDoorColor;

typedef enum {
    ROOM_DOOR_FACING_LEFT = MM_DOOR_FACING_LEFT,
    ROOM_DOOR_FACING_RIGHT = MM_DOOR_FACING_RIGHT,
    ROOM_DOOR_FACING_UP = MM_DOOR_FACING_UP,
    ROOM_DOOR_FACING_DOWN = MM_DOOR_FACING_DOWN
} RoomDoorFacing;

typedef struct {
    Vect2D_s16 position; /* Upper-left corner in world pixels. */
    u16 target_room; /* ROOM_NO_CONNECTION until the route is confirmed. */
    Vect2D_s16 target_spawn;
    RoomDoorColor color;
    RoomDoorFacing facing;
    u16 link; /* Index of this door in the room's node of rooms/world.json. */
} RoomDoorDef;

/* A platform that carries Samus out of the room, and that brings her in. */
typedef struct {
    s16 x, y; /* Its centre and where her feet are, at rest. */
    s16 away; /* Where her feet are at the other end of its way in the room, off the picture. */
    u16 target_room; /* The one at the other end, with its own platform. */
} RoomElevator;

typedef struct room_def {
    const TileSet *tileset_fg, *tileset_bg;
    const MapDefinition *map_fg, *map_bg; /* map_bg is 256x256 and goes at 3/4 of the camera; NULL with a sky. */
    const TileMap *sky; /* 32 tiles wide, follows the camera and drifts in bands, or as water. */
    const Palette *palette_fg, *palette_bg;
    u16 map_width, map_height;
    u16 water; /* First pixel row under water; 0 in a dry room. */
    const u8 *map_collision;
    const u16 *map_rows; /* Where each row starts in it (MmWorld). */
    Vect2D_s16 player_initial_pos;
    const MmCameraZone *camera_zones;
    u16 camera_zone_count;
    const RoomEnemySpawn *enemy_spawns;
    u16 enemy_spawn_count;
    const RoomDoorDef *doors;
    u16 door_count;
    const MmItem *items; /* Tanks and upgrades; flags are unique in the whole game. */
    u16 item_count;
    const MmBlock *blocks; /* Destructible; index i is collision value MM_TILE_BLOCK + i. */
    u16 block_count;
    const MmRect *spikes; /* Solid, and they hurt to the touch. */
    u16 spike_count;
    const RoomElevator *elevator; /* NULL in nearly all of them. */
} room_def;
