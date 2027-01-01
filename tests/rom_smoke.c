/* Alternate ROM entry point: exercises production game/render/audio without
   timing-sensitive desktop key injection. Not linked into the release ROM. */
/* The checks are as large as the game: small code leaves its ROM under the limit. */
#pragma GCC optimize ("Os")
#include "game.h"
#include "filescreen.h"
#include "title.h"
#include "soundtest.h"
#include "music.h"
#include "death.h"
#include "pause.h"
#include "pause_art.h"
#include "title_art.h"
#include "player_anim.h"
#include "resources.h"
#include "world_map.h"
#include "out/sm_wall.h"
#include "out/sm_land_shoot.h"
#include "out/sm_moonwalk.h"

/* An item stops the game for 6 s. Only the check of the items waits for it: the others would measure a still game. */
static u16 smoke_color(u16 index);
static bool items_wait;
static void update(Game *g, MmInput input)
{
    game_update(g, input);
    if (!items_wait) g->item_pause = 0;
}
#define game_update update

/* Puts Samus somewhere. The view slides to a place on the same screen; to another one it goes with her, as in a new room. */
static void place(Game *g, int x, int y)
{
    int dx = mm_pixel(g->player.x) - x, dy = mm_pixel(g->player.y) - y;
    if (dx < -64 || dx > 64 || dy < -64 || dy > 64) g->sky_row = -1;
    mm_samus_init(&g->player, x, y);
}

#ifndef MM_SMOKE_ROOM
#define MM_SMOKE_ROOM ROOM_CRATERIA_1
#endif

/* Read by scripts/smoke_test.py through BlastEm's GDB protocol: 0 running, 1 pass, 2 fail. */
volatile u16 mm_smoke_result;
volatile u16 mm_smoke_doors, mm_smoke_ship[5]; /* Failures of the red doors and the ship; frames in it, of a new game and missed. */
/* Groups of checks to run, written by the GDB runner at mm_smoke_begin so independent groups run in
   parallel emulators. Each group starts from a fresh game_init; 0 runs every group in sequence. */
enum {
    MM_SMOKE_PLAYER = 1, MM_SMOKE_PROFILE_A = 2, MM_SMOKE_ROOMS = 4, MM_SMOKE_COMBAT = 8,
    MM_SMOKE_MOVES = 16, MM_SMOKE_PROFILE_B = 32, MM_SMOKE_VIDEO = 64, MM_SMOKE_WORLD = 128, MM_SMOKE_PROFILE_C = 256,
    MM_SMOKE_PROFILE_D = 512, MM_SMOKE_PROFILE_E = 1024, MM_SMOKE_RANDOM_A = 2048, MM_SMOKE_RANDOM_B = 4096,
    MM_SMOKE_RANDOM_C = 8192, MM_SMOKE_PROFILE_F = 16384, MM_SMOKE_BRINSTAR = 32768,
    MM_SMOKE_TORIZO = 65536, MM_SMOKE_MENUS = 131072, MM_SMOKE_SPRITES = 262144,
    MM_SMOKE_RANDOM_D = 524288
};
volatile u32 mm_smoke_part;
volatile u32 mm_smoke_failure; /* Failure bitmask, printed through the GDB API. */
volatile u16 mm_smoke_hud_failure; /* Status bar checks (7.1); the main mask has no bit left. */
volatile u16 mm_smoke_menus; /* What failed in the menus outside the game. */
volatile u16 mm_smoke_opening[2]; /* Frames of the opening, and the ones lost while a picture moves. */
volatile u16 mm_smoke_enemy_failure; /* Enemy core and pool checks (5.1). */
/* Chunked VDP readback stays within RAM. The GDB runner optionally saves these
   checkpoints to reconstruct video from the emulator's VRAM, CRAM and SAT. */
volatile u16 mm_smoke_video[4096];
volatile u16 mm_smoke_video_header[76];
volatile u16 mm_smoke_video_chunk;
/* VRAM tiles available, tiles used by each room, then heap bytes free at the start and after each
   trip through the doors, and the largest free block at the end. */
volatile u16 mm_smoke_memory[ROOM_COUNT + 1];
volatile u16 mm_smoke_world_failure; /* Items, blocks, abilities and save checks (7.2-7.4). */
volatile u16 mm_smoke_sprites[3]; /* Most hardware sprites in a frame, on a line, and fewest free sprite tiles. */
volatile u16 mm_smoke_perf[10]; /* CPU/DMA/missed VInts per jump, then initial/minimum camera Y. */
/* Frame profile per scenario: fewest scanlines left before the next VBlank, frames with under
   MM_PROFILE_TIGHT lines left, VInts missed, largest DMA queue in bytes. */
#define MM_PROFILE_SCENARIOS 32
#define MM_PROFILE_TIGHT 16
volatile u16 mm_smoke_profile[MM_PROFILE_SCENARIOS][4];


/* The Landing Site has no enemies; these checks create a Zoomer when they need it and return its
   pool index. */
static int ensure_zoomer(Game *g)
{
    int i;
    for (i = 0; i < g->enemies.count; ++i)
        if (g->enemies.enemies[i].kind == MM_ENEMY_ZOOMER) return i;
    return mm_enemy_spawn(&g->enemies, MM_ENEMY_ZOOMER, 400, 1216, MM_CRAWL_FLOOR_RIGHT);
}

/* Empties the room of enemies and leaves one, inactive until the check places it. */
static MmEnemy *only_enemy(Game *g, int kind)
{
    mm_enemy_pool_init(&g->enemies);
    mm_enemy_spawn(&g->enemies, kind, 0, 0, 0);
    g->enemies.enemies[0].active = 0;
    return &g->enemies.enemies[0];
}

/* Samus placed at pos stands in the open, inside the room. */
static int spawn_valid(const room_def *room, Vect2D_s16 pos)
{
    MmWorld world;
    MmBody player;
    world.tiles = room->map_collision;
    world.row_at = room->map_rows;
    world.columns = room->map_width / MM_TILE;
    world.rows = room->map_height / MM_TILE;
    mm_samus_init(&player, pos.x, pos.y);
    return !mm_blocked(&world, &player, mm_pixel(player.x), mm_pixel(player.y)) &&
        mm_pixel(player.x) + player.hitbox.right <= room->map_width &&
        mm_pixel(player.y) + player.hitbox.bottom <= room->map_height;
}

/* Etapa 6.5: the room graph in ROM is consistent, and every catalog room is a node whose doors it draws;
   a door is connected exactly when the room beyond it is built. */
static int world_map_valid(void)
{
    u16 i;
    if (WORLD_NODE_COUNT != 38 || !mm_world_consistent(world_nodes, WORLD_NODE_COUNT)) return 0;
    for (i = 0; i < ROOM_COUNT; ++i) {
        const room_def *room = room_get(i);
        int node = mm_world_node_of_room(world_nodes, WORLD_NODE_COUNT, i), door, connected = room->elevator ? 1 : 0, expected = 0;
        if (node < 0 || world_nodes[node].door_count < room->door_count) return 0; /* Fewer: an elevator is no door. */
        for (door = 0; door < room->door_count; ++door) connected += room->doors[door].target_room != ROOM_NO_CONNECTION;
        for (door = 0; door < world_nodes[node].door_count; ++door) {
            int to = world_nodes[node].doors[door].to;
            expected += to != MM_NO_NODE && world_nodes[to].room != MM_NO_NODE;
        }
        if (connected != expected) return 0;
    }
    return mm_world_reach(world_nodes, WORLD_NODE_COUNT, WORLD_NODE_91F8, (int[WORLD_NODE_COUNT]){0}, WORLD_NODE_COUNT) == 33;
}

static int room_catalog_valid(void)
{
    u16 i;
    for (i = 0; i < ROOM_COUNT; ++i) {
        const room_def *room = room_get(i);
        int door;
        if (!room || !room->tileset_fg || !room->tileset_bg || !room->map_fg || !room->map_bg == !room->sky ||
            !room->palette_fg || !room->palette_bg || !room->map_collision ||
            !room->map_width || !room->map_height || room->map_width % MM_TILE || room->map_height % MM_TILE ||
            (room->camera_zone_count && !room->camera_zones) ||
            (room->enemy_spawn_count && !room->enemy_spawns) || (room->door_count && !room->doors)) return 0;
        if (!spawn_valid(room, room->player_initial_pos)) return 0;
        for (door = 0; door < room->door_count; ++door) {
            const RoomDoorDef *entry = &room->doors[door];
            MmRect rect = mm_door_rect(entry->position.x, entry->position.y, entry->facing);
            if (entry->position.x < 0 || entry->position.y < 0 ||
                rect.right > room->map_width || rect.bottom > room->map_height ||
                entry->color > ROOM_DOOR_GREEN || entry->facing > ROOM_DOOR_FACING_DOWN) return 0;
            if (entry->target_room != ROOM_NO_CONNECTION &&
                (entry->target_room >= ROOM_COUNT || !spawn_valid(room_get(entry->target_room), entry->target_spawn))) return 0;
        }
    }
    return room_get(ROOM_COUNT) == NULL && room_get(ROOM_CRATERIA_1)->door_count == 4 && world_map_valid();
}

static int jump_performance(Game *g)
{
    int spin, frame, i, failed = 0;
    for (i = 0; i < 10; ++i) mm_smoke_perf[i] = 0;
    for (spin = 0; spin < 2; ++spin) {
        int start_y, min_y, saw_spin = 0;
        place(g, 1493, 1176);
        mm_weapon_init(&g->weapon);
        for (frame = 0; frame < 40; ++frame) {
            game_update(g, (MmInput){.axis = spin && frame >= 32 ? 1 : 0});
            SYS_doVBlankProcess();
        }
        start_y = min_y = g->camera.y;
        for (frame = 0; frame < 110; ++frame) {
            u32 start = vtimer;
            u16 bytes, load;
            game_update(g, (MmInput){.axis = spin, .jump_pressed = frame == 0, .jump_held = 1});
            if (g->camera.y < min_y) min_y = g->camera.y;
            if (g->player.spin_jumping) saw_spin = 1;
            bytes = DMA_getQueueTransferSize();
            SYS_doVBlankProcess();
            load = SYS_getCPULoad();
            if (load > mm_smoke_perf[spin * 3]) mm_smoke_perf[spin * 3] = load;
            if (bytes > mm_smoke_perf[spin * 3 + 1]) mm_smoke_perf[spin * 3 + 1] = bytes;
            if (vtimer > start + 1) mm_smoke_perf[spin * 3 + 2] += vtimer - start - 1;
        }
        /* Ensure the probe actually jumped through the 1024 boundary, rather
           than passing while stuck on a slope or below a ceiling. */
        mm_smoke_perf[6 + spin * 2] = start_y;
        mm_smoke_perf[7 + spin * 2] = min_y;
        if (start_y != 1024 || start_y - min_y < 24 || saw_spin != spin ||
            mm_smoke_perf[spin * 3 + 2] || mm_smoke_perf[spin * 3 + 1] > 2816) failed = 1;
    }
    return failed;
}
static void idle(Game *g, int frames);

/* B8: alternating the d-pad mid spin jump must keep the spin state, pose and rendered row
   until landing, and the spin rotation itself must keep progressing across direction
   changes (a facing flip must not restart the strip at frame 0). Details of the first
   failing frame go to mm_smoke_perf[8]/[9]. */
static int spin_alternate(Game *g)
{
    static const int periods[] = {1, 5};
    int p, frame, failed = 0;
    for (p = 0; p < 2; ++p) {
        int period = periods[p], saw_spin = 0, landed = 0, max_frame = 0;
        place(g, 256, 1176);
        mm_weapon_init(&g->weapon);
        for (frame = 0; frame < 20; ++frame) {
            game_update(g, (MmInput){.axis = 1});
            SYS_doVBlankProcess();
        }
        for (frame = 0; frame < 140; ++frame) {
            MmInput input = {.axis = (frame / period) % 2 ? 1 : -1,
                             .jump_pressed = frame == 0, .jump_held = 1};
            game_update(g, input);
            SYS_doVBlankProcess();
            if (g->player.spin_jumping) saw_spin = 1;
            if (g->player.grounded) { landed = 1; break; }
            if (!g->player.spin_jumping || g->player.pose != MM_POSE_SPIN ||
                (g->animation != PLAYER_ANIM_SPIN_R && g->animation != PLAYER_ANIM_SPIN_L)) {
                if (!failed) {
                    mm_smoke_perf[8] = (u16)(p * 1000 + frame);
                    mm_smoke_perf[9] = g->animation;
                }
                failed = 1;
                break;
            }
            if (g->sprite->frameInd > max_frame) max_frame = g->sprite->frameInd;
        }
        if (!saw_spin || !landed || max_frame < 4) {
            if (!failed) {
                mm_smoke_perf[8] = (u16)(p * 1000 + 900);
                mm_smoke_perf[9] = (u16)max_frame;
            }
            failed = 1;
        }
        idle(g, 120);
    }
    return failed;
}
/* The plain spin turns at the pace measured in the original: 4 ticks, then 3 and 2 in turns. */
static int spin_pace(Game *g)
{
    int frame, last = -1, ticks = 0, seen = 0;
    place(g, 256, 1176);
    for (frame = 0; frame < 20; ++frame) { game_update(g, (MmInput){.axis = 1}); SYS_doVBlankProcess(); }
    for (frame = 0; frame < 60 && seen < 12; ++frame) {
        game_update(g, (MmInput){.axis = 1, .jump_pressed = frame == 0, .jump_held = 1});
        SYS_doVBlankProcess();
        if (!g->player.spin_jumping || (g->animation & ~1) != PLAYER_ANIM_SPIN_R) continue;
        if (g->sprite->frameInd == last) { ++ticks; continue; }
        if (last >= 0) {
            if (ticks != (!last ? 4 : last & 1 ? 3 : 2)) return 1;
            ++seen;
        }
        last = g->sprite->frameInd; ticks = 1;
    }
    idle(g, 120);
    return seen < 12;
}
/* Scanlines left before the next VBlank once the game logic of a frame has finished. In the
   224-line picture, lines 0..223 are drawn and anything later is still in VBlank, where the
   work is early (the headroom is then a whole frame); a VInt already taken shows as missed. */
static u16 scanlines_left(void)
{
    u16 line = GET_VCOUNTER;
    return line < 224 ? 224 - line : 224;
}

typedef struct {
    int x, y, axis, jump, shoot, room;
    int run; /* Dash held, and off the ground sooner: the camera moves the fastest. */
    u32 abilities; /* Bits of MM_ITEM_* she has on top of her own. */
} ProfileScenario;

static const ProfileScenario profile_scenarios[MM_PROFILE_SCENARIOS] = {
    {256, 1176, 0, 0, 0, ROOM_CRATERIA_1},  /* standing still, Zoomer on screen */
    {256, 1176, 1, 0, 0, ROOM_CRATERIA_1},  /* walking, camera scrolling sideways */
    {256, 1176, 0, 1, 0, ROOM_CRATERIA_1},  /* standing jumps */
    {256, 1176, 1, 1, 0, ROOM_CRATERIA_1},  /* walking spin jumps */
    {256, 1176, 1, 1, 1, ROOM_CRATERIA_1},  /* spin jumps shooting */
    {1493, 1176, 1, 1, 0, ROOM_CRATERIA_1}, /* spin jumps over the sky seam */
    {216, 128, 0, 1, 0, ROOM_CRATERIA_2},   /* standing jumps between two Alcoons */
    {216, 128, 1, 1, 1, ROOM_CRATERIA_2},   /* spin jumps shooting among them */
    {500, 100, 1, 1, 1, ROOM_CRATERIA_3},   /* the same among the Wavers */
    {640, 120, 1, 1, 1, ROOM_CRATERIA_4},   /* under the three Skrees */
    {380, 1040, 1, 1, 1, ROOM_CRATERIA_4},  /* among the Zoomers at the bottom */
    {384, 620, 1, 1, 1, ROOM_CRATERIA_4},   /* halfway down the shaft */
    {110, 100, 0, 1, 1, ROOM_CRATERIA_5},   /* narrow: walking would reach a door */
    {300, 100, 1, 1, 1, ROOM_CRATERIA_6},   /* the Mellows and the Rio */
    {560, 100, 1, 1, 1, ROOM_CRATERIA_7},   /* a Kihunter */
    {388, 420, 1, 1, 1, ROOM_CRATERIA_7},   /* the Scisers of the shaft */
    {230, 90, 1, 1, 1, ROOM_CRATERIA_8},    /* over and into the water */
    {110, 100, 0, 1, 1, ROOM_CRATERIA_9},
    {128, 90, 1, 1, 1, ROOM_CRATERIA_10},   /* the Zebbo and the Yapping Maw */
    {1100, 100, 1, 1, 1, ROOM_CRATERIA_10},
    {364, 80, 1, 1, 1, ROOM_CRATERIA_11},   /* off the first ledge and down the shaft */
    {380, 150, 1, 1, 1, ROOM_CRATERIA_14},  /* twelve Mellows */
    {520, 520, 1, 1, 1, ROOM_CRATERIA_16},  /* the long slope, with its Wavers and Zoomers */
    {400, 150, 1, 1, 1, ROOM_CRATERIA_17},
    {256, 1176, 1, 1, 0, ROOM_CRATERIA_1, 1, 0},  /* running spin jumps, with each kind of spin */
    {256, 1176, 1, 1, 0, ROOM_CRATERIA_1, 1, 1 << MM_ITEM_SPACE_JUMP},
    {256, 1176, 1, 1, 0, ROOM_CRATERIA_1, 1, 1 << MM_ITEM_SCREW_ATTACK},
    {216, 128, 1, 1, 0, ROOM_CRATERIA_2, 1, 0},
    {380, 1040, 1, 1, 0, ROOM_CRATERIA_4, 1, 0},
    {128, 90, 1, 1, 0, ROOM_CRATERIA_10, 1, 0},
    {380, 150, 1, 1, 0, ROOM_CRATERIA_14, 1, 0},
    {520, 520, 1, 1, 0, ROOM_CRATERIA_16, 1, 0},
};

/* Measures the scenarios from first up to (not including) end. Returns 1 if any of them lost a frame. */
static int frame_profile(Game *g, int first, int end)
{
    int s, frame, lost = 0;
    const room_def *home = g->room;
    u16 home_index = g->room_index;
    MmBody saved_player = g->player;
    u32 abilities = g->progress.abilities;
    ensure_zoomer(g); /* The first scenarios measure with it on screen. */
    for (s = first; s < end; ++s) {
        const ProfileScenario *sc = &profile_scenarios[s];
        volatile u16 *out = mm_smoke_profile[s];
        u16 left_min = 0xFFFF, tight = 0, missed = 0, dma_max = 0;
        if (g->room_index != sc->room) game_change_room(g, sc->room, (Vect2D_s16){sc->x, sc->y}, -1);
        place(g, sc->x, sc->y);
        g->shaft_open = sc->y > 224;
        mm_weapon_init(&g->weapon);
        mm_health_init(&g->health);
        g->progress.abilities = abilities | sc->abilities;
        for (frame = 0; frame < 40; ++frame) {
            game_update(g, (MmInput){0});
            SYS_doVBlankProcess();
        }
        for (frame = 0; frame < 300; ++frame) {
            int phase = frame % 70;
            u32 start = vtimer;
            u16 bytes, left;
            /* The walk turns around every 90 frames, so it never reaches a door. */
            MmInput input = {.axis = frame / 90 % 2 ? -sc->axis : sc->axis, .jump_pressed = sc->jump && phase == 0,
                             .jump_held = sc->jump && phase < 40, .run_held = sc->run,
                             .shoot_pressed = sc->shoot && frame % 10 == 0, .shoot_held = sc->shoot};
            if (g->health.energy < 60) g->health.energy = g->health.energy_max; /* A death would end the game. */
            game_update(g, input);
            bytes = DMA_getQueueTransferSize();
            left = scanlines_left();
            SYS_doVBlankProcess();
            if (vtimer > start + 1) { missed += vtimer - start - 1; left = 0; }
            if (left < left_min) left_min = left;
            if (left < MM_PROFILE_TIGHT) ++tight;
            if (bytes > dma_max) dma_max = bytes;
        }
        out[0] = left_min; out[1] = tight; out[2] = missed; out[3] = dma_max;
        if (missed) lost = 1;
    }
    g->progress.abilities = abilities;
    /* The checks after this one start from the room and pose they had before. */
    if (g->room_index != home_index) game_change_room(g, home_index, home->player_initial_pos, -1);
    g->player = saved_player;
    mm_weapon_init(&g->weapon);
    return lost;
}

/* Someone playing with no plan: walks, runs, jumps, aims and shoots at random, dropped every four seconds next to
   an enemy or anywhere else. It finds the frames that scenarios chosen by hand do not. Always the same for a build. */
#define RANDOM_FRAMES 720
#define RANDOM_MISSED 3 /* Single frames that may be late in a group, about one in a minute of play. */
volatile u16 mm_smoke_random[4][4]; /* Of each group: frames, frames running out, frames missed, most of them in a row. */
volatile u32 mm_smoke_routes; /* A bit for each route that failed, the round trip or the save. */
volatile u32 mm_smoke_brinstar; /* What failed in brinstar(). */
volatile u16 mm_smoke_climb; /* What failed in climb(). */
static u16 random_seed;

static u16 random_next(void)
{
    random_seed = (random_seed >> 1) ^ (-(random_seed & 1) & 0xB400);
    return random_seed;
}

static void random_place(Game *g)
{
    int tries, x, y;
    for (tries = 0; tries < 30; ++tries) {
        if (g->enemies.count && (random_next() & 3)) {
            const MmEnemy *e = &g->enemies.enemies[random_next() % (u16)g->enemies.count];
            x = mm_pixel(e->x) + (random_next() & 127) - 84;
            y = mm_pixel(e->y) - (random_next() & 63);
        } else {
            x = random_next() % (u16)(g->room->map_width - 48);
            y = random_next() % (u16)(g->room->map_height - 64);
        }
        if (x < 40 || y < 16 || x > g->room->map_width - 88 || y > g->room->map_height - 64) continue;
        place(g, x, y);
        if (!mm_blocked(&g->world, &g->player, x, y)) break;
    }
    g->sky_row = -1;
    g->shaft_open = g->player.y > 224 * MM_UNIT;
}

static int random_play(Game *g, int first, int end, volatile u16 *out)
{
    int room;
    random_seed = 0xACE1;
    for (room = first; room < end; ++room) {
        MmInput input = {0};
        u16 frame, hold = 0, jump = 0, shoot = 0, skip = 0;
        if (g->room_index != room && !game_change_room(g, room, room_get(room)->player_initial_pos, -1)) return 1;
        for (frame = 0; frame < RANDOM_FRAMES; ++frame) {
            u32 start;
            u16 left, missed;
            if (frame % 240 == 0) { random_place(g); skip = 3; }
            if (!hold) {
                u16 pick = random_next();
                hold = 10 + (random_next() & 63);
                input.axis = (pick & 7) < 4 ? 1 : (pick & 7) < 7 ? -1 : 0;
                input.run_held = pick >> 3 & 1;
                shoot = pick >> 4 & 3;
                input.aim_y = (pick >> 6 & 7) == 0 ? -1 : (pick >> 6 & 7) == 1;
                input.aim_diagonal = (pick >> 9 & 7) == 0 ? 1 : (pick >> 9 & 7) == 1 ? -1 : 0;
            }
            --hold;
            input.jump_pressed = 0;
            if (jump) --jump;
            else if (g->player.grounded && !(random_next() & 15)) { jump = 8 + (random_next() & 31); input.jump_pressed = 1; }
            input.jump_held = jump != 0;
            input.shoot_pressed = shoot && frame % 9 == 0;
            input.shoot_held = shoot == 1 ? frame % 9 < 4 : shoot != 0;
            if (g->health.energy < 60) g->health.energy = g->health.energy_max;
            start = vtimer;
            game_update(g, input);
            left = scanlines_left();
            SYS_doVBlankProcess();
            if (g->room_index != room) { /* Through a door: the fade is no frame of play. */
                if (!game_change_room(g, room, room_get(room)->player_initial_pos, -1)) return 1;
                skip = 3;
            }
            if (skip) { --skip; continue; }
            missed = vtimer - start - 1;
            ++out[0];
            if (missed || left < MM_PROFILE_TIGHT) ++out[1];
            out[2] += missed;
            if (missed > out[3]) out[3] = missed;
        }
    }
    return out[2] > RANDOM_MISSED || out[3] > 1;
}

/* The made-up room of the tests that need one. Shared: with one each, the heap was too small to unpack a background. */
static unsigned char test_tiles[64 * 32];
static u16 plain_rows[32];
static MmSave test_save; /* Shared too. */
/* The rows of a made-up room: one after the other. */
static const u16 *plain(u16 columns)
{
    u16 i;
    for (i = 0; i < 32; ++i) plain_rows[i] = i * columns;
    return plain_rows;
}

/* VRAM from first_tile on holds exactly the tiles of set (read back through the VDP). */
static int vram_holds(const TileSet *set, u16 first_tile)
{
    vu32 *control = (vu32 *)VDP_CTRL_PORT;
    vu16 *data = (vu16 *)VDP_DATA_PORT;
    TileSet *raw = set->compression == COMPRESSION_NONE ? NULL : unpackTileSet(set, NULL);
    const u16 *expected = (const u16 *)(raw ? raw->tiles : set->tiles);
    u16 i, ok = raw || set->compression == COMPRESSION_NONE;
    if (!ok) return 0;
    SYS_disableInts();
    VDP_setAutoInc(2);
    *control = VDP_READ_VRAM_ADDR((u32)first_tile * 32);
    for (i = 0; i < set->numTile * 16; ++i) if (*data != expected[i]) { ok = 0; break; }
    SYS_enableInts();
    if (raw) MEM_free(raw);
    return ok;
}

/* The cave behind the room fills the plane, twice across, and is at 3/4 of the camera. */
static int cave_follows(const Game *g)
{
    static u16 cells[64];
    vu32 *const control = (vu32 *)VDP_CTRL_PORT;
    vu16 *const data = (vu16 *)VDP_DATA_PORT;
    u16 row, column, ok = 1;
    if (g->room->sky || g->shake) return 1;
    SYS_disableInts();
    VDP_setAutoInc(2);
    *control = VDP_READ_VRAM_ADDR((u32)VDP_HSCROLL_TABLE + 2);
    if ((*data & 0x3FF) != (-(g->camera.x * 3 >> 2) & 0x3FF)) ok = 0;
    *control = VDP_READ_VSRAM_ADDR(2);
    if ((*data & 0x3FF) != ((g->camera.y * 3 >> 2) & 0x3FF)) ok = 0;
    for (row = 0; row < 32; ++row) {
        if (!(row & 1)) MAP_getTilemapRect(g->background, 0, row >> 1, 16, 1, FALSE, cells);
        *control = VDP_READ_VRAM_ADDR((u32)VDP_getPlaneAddress(BG_B, 0, row));
        for (column = 0; column < 64; ++column) if (*data != cells[(row & 1) * 32 + (column & 31)]) ok = 0;
    }
    SYS_enableInts();
    return ok;
}

/* The room on screen is the room in memory: tiles in VRAM, palettes in CRAM, collision and maps. */
static int room_loaded(const Game *g)
{
    const room_def *room = g->room;
    return g->world.tiles == room->map_collision && g->world.columns == room->map_width / MM_TILE &&
        g->world.rows == room->map_height / MM_TILE && g->foreground && !g->background == !!room->sky &&
        /* Under water PAL0 has two versions: surface_split() reads them. */
        (room->water || PAL_getColor(1) == room->palette_fg->data[1]) && PAL_getColor(17) == room->palette_bg->data[1] &&
        PAL_getColor(33) == pal_samus_power_suit.data[1] &&
        vram_holds(room->tileset_fg, TILE_USER_INDEX) &&
        vram_holds(room->tileset_bg, TILE_USER_INDEX + room->tileset_fg->numTile) &&
        cave_follows(g) &&
        !mm_blocked(&g->world, &g->player, mm_pixel(g->player.x), mm_pixel(g->player.y));
}

/* Walks until the room changes (or gives up after 240 frames); returns the frames it took. */
static int walk_through(Game *g, int axis)
{
    const room_def *start = g->room;
    int frame;
    for (frame = 0; frame < 240 && g->room == start; ++frame) {
        game_update(g, (MmInput){.axis = axis});
        SYS_doVBlankProcess();
    }
    return g->room == start ? -1 : frame;
}

static void idle(Game *g, int frames)
{
    while (frames--) {
        game_update(g, (MmInput){0});
        SYS_doVBlankProcess();
    }
}

/* Etapa 6.6.3: the cap sprite is visible, shows the lock's frame and covers the room's
   32x64 door, mirrored for a door in the right wall. */
static int door_art(const Game *g, int door)
{
    const Sprite *sprite = g->door_sprites[door];
    const RoomDoorDef *def = &g->room->doors[door];
    int left = def->position.x, x = left - g->camera.x, y = def->position.y - g->camera.y;
    /* A door that cannot show (its art is at most 64 px) must be hidden, not animated. */
    if (sprite && (x <= -64 || x >= 256 || y <= -64 || y >= 224))
        return SPR_getVisibility((Sprite *)sprite) == HIDDEN;
    /* Sprite coordinates carry the engine's +0x80 offset for negative screen positions. */
    if (!sprite || SPR_getVisibility((Sprite *)sprite) != AUTO_FAST ||
        sprite->frameInd != mm_lock_frame(&g->door_locks[door]) ||
        sprite->x != left - g->camera.x + 0x80 ||
        sprite->y != def->position.y - g->camera.y + 0x80)
        return 0;
    return ((sprite->attribut & TILE_ATTR_HFLIP_MASK) != 0) ==
        (def->facing == ROOM_DOOR_FACING_LEFT);
}

/* Walks into the room's shut door at lock_index and shoots it; returns the tick that started
   the opening, or -1 if it stayed shut. */
static int shoot_door(Game *g, int lock_index)
{
    int frame;
    for (frame = 0; frame < 30 && g->door_locks[lock_index].state == MM_DOOR_CLOSED; ++frame) {
        game_update(g, (MmInput){.shoot_pressed = frame == 0, .shoot_held = 1});
        SYS_doVBlankProcess();
    }
    return g->door_locks[lock_index].state == MM_DOOR_OPENING && g->sounds & MM_SOUND_DOOR ? frame : -1;
}

static int reopen(Game *g, int door, int axis)
{
    int i;
    idle(g, MM_DOOR_OPEN_TICKS + 1);
    if (g->door_locks[door].state != MM_DOOR_CLOSED || !door_art(g, door)) return 0;
    for (i = 0; i < 10; ++i) {
        game_update(g, (MmInput){.axis = axis});
        SYS_doVBlankProcess();
    }
    if (shoot_door(g, door) < 0) return 0;
    idle(g, MM_DOOR_OPEN_TICKS);
    return g->door_locks[door].state == MM_DOOR_OPEN;
}

/* Etapa 6.6.2, with the real doors: a shut cap stops Samus and her beams; a beam opens a blue
   door after its animation, and only then can she cross. Arriving in a room leaves the paired
   door open until the player clears it. Etapa 6.4: three round trips return every byte of heap, and each room
   fits in VRAM. */
/* Jumps in place shooting up or down until the door opens and the room changes. */
static int jump_through(Game *g, int door, int aim)
{
    const room_def *start = g->room;
    int frame;
    for (frame = 0; frame < 400 && g->room == start; ++frame) {
        int phase = frame % 60;
        game_update(g, (MmInput){.jump_pressed = phase == 0, .jump_held = phase < 25, .aim_y = phase > 10 && phase < 20 ? aim : 0,
                                 .shoot_pressed = phase == 15, .shoot_held = phase == 15});
        SYS_doVBlankProcess();
    }
    return g->room == start ? 0 : frame;
}

static void video_dump(Game *g, int scene);
#define ITEM_NAME_WAIT 32 /* Its name goes away. */

/* 92FD and 96BA, joined by a floor door and a ceiling door; then the bomb wall of the first alcove of 96BA and
   its lowest screen. */
static int climb(Game *g)
{
    int i, failed = 0;
    if (!game_change_room(g, ROOM_CRATERIA_4, (Vect2D_s16){370, 1184}, -1)) return 1;
    idle(g, 20);
    if (!g->player.grounded || !jump_through(g, 4, 1) || g->room_index != ROOM_CRATERIA_11) return 2;
    if (mm_pixel(g->player.x) != 370 || g->player.vy <= 0 || g->door_locks[0].state != MM_DOOR_OPEN) failed |= 4;
    if (!room_loaded(g)) failed |= 8;
    idle(g, 60);
    if (!g->player.grounded || mm_pixel(g->player.y) != 80 || g->door_locks[0].state != MM_DOOR_CLOSED) failed |= 16;
    video_dump(g, 23);
    if (!jump_through(g, 0, -1) || g->room_index != ROOM_CRATERIA_4) return failed | 32;
    if (mm_pixel(g->player.x) != 370 || !room_loaded(g)) failed |= 64;
    idle(g, 90); /* The cap shut under her holds her. */
    if (!g->player.grounded || mm_pixel(g->player.y) != 1184 || g->door_locks[4].state != MM_DOOR_CLOSED) failed |= 128;
    if (!game_change_room(g, ROOM_CRATERIA_11, (Vect2D_s16){454, 48}, -1)) return failed | 256;
    g->progress.abilities |= 1 << MM_ITEM_BOMBS | 1 << MM_ITEM_MORPH_BALL;
    mm_progress_apply(&g->progress, &g->player, &g->weapon);
    for (i = 0; i < 2; ++i) {
        game_update(g, (MmInput){.down_pressed = 1, .aim_y = 1});
        SYS_doVBlankProcess();
        idle(g, 5);
    }
    game_update(g, (MmInput){.shoot_pressed = 1, .shoot_held = 1});
    SYS_doVBlankProcess();
    for (i = 0; i < 140; ++i) { game_update(g, (MmInput){.axis = i > 60}); SYS_doVBlankProcess(); }
    if (!g->player.ball || !g->broken_blocks[0] || mm_pixel(g->player.x) < 512 || g->camera.x <= 256) failed |= 512;
    video_dump(g, 24);
    place(g, 400, 2160);
    idle(g, 20);
    if (!g->player.grounded || g->camera.x != 256 || g->camera.y != 2048) failed |= 1024;
    video_dump(g, 25);
    return failed;
}

/* The rooms behind the doors of 92FD and of 96BA: through each door and back, then the save station and the elevator. */
static u32 routes(Game *g)
{
    static const struct { u8 from, door, to; s8 axis; s16 x, y; } way[] = {
        {ROOM_CRATERIA_4, 5, ROOM_CRATERIA_12, -1, 296, 624}, {ROOM_CRATERIA_4, 6, ROOM_CRATERIA_13, -1, 296, 880},
        {ROOM_CRATERIA_4, 3, ROOM_CRATERIA_14, 1, 944, 624}, {ROOM_CRATERIA_14, 1, ROOM_CRATERIA_15, 1, 700, 112},
        {ROOM_CRATERIA_4, 0, ROOM_CRATERIA_16, -1, 40, 112}, {ROOM_CRATERIA_11, 3, ROOM_CRATERIA_17, 1, 440, 2160},
        {ROOM_CRATERIA_17, 1, ROOM_CRATERIA_18, 1, 700, 112}
    };
    u32 failed = 0;
    u16 i, n;
    for (i = 0; i < sizeof way / sizeof *way; ++i) {
        if (!game_change_room(g, way[i].from, (Vect2D_s16){way[i].x, way[i].y}, -1)) return failed | 1UL << 31;
        for (n = 0; n < g->enemies.count; ++n) g->enemies.enemies[n].active = 0;
        g->player.facing_left = way[i].axis < 0;
        idle(g, 20);
        if (g->room->doors[way[i].door].color == ROOM_DOOR_RED) mm_lock_init(&g->door_locks[way[i].door], 1);
        else {
            if (shoot_door(g, way[i].door) < 0) failed |= 1UL << i;
            idle(g, MM_DOOR_OPEN_TICKS);
        }
        if (walk_through(g, way[i].axis) < 0 || g->room_index != way[i].to || !room_loaded(g)) { failed |= 1UL << (i + 8); continue; }
        idle(g, 25);
        video_dump(g, 26 + i);
        for (n = 0; n < g->room->door_count && g->room->doors[n].target_room != way[i].from; ++n) ;
        for (int e = 0; e < g->enemies.count; ++e) g->enemies.enemies[e].active = 0;
        if (way[i].to == ROOM_CRATERIA_15) { /* She drops off the ledge of the door at once: the way back starts on it. */
            place(g, 12, 112);
            mm_lock_init(&g->door_locks[0], 1);
            if (walk_through(g, -1) < 0 || g->room_index != way[i].from) failed |= 1UL << (i + 16);
        } else if (g->room->doors[n].color == ROOM_DOOR_BLUE && (!reopen(g, n, -way[i].axis) || walk_through(g, -way[i].axis) < 0 ||
            g->room_index != way[i].from)) failed |= 1UL << (i + 16);
    }
    if (!game_change_room(g, ROOM_CRATERIA_12, (Vect2D_s16){76, 120}, -1)) return failed | 1UL << 31;
    idle(g, 20);
    g->health.energy = 50;
    game_update(g, (MmInput){.aim_y = 1, .down_pressed = 1});
    /* It saves what she has, and does not refill her as the ship does. */
    if (!savefile_read(&test_save) || test_save.station != MM_STATION_CRATERIA) failed |= 1UL << 24;
    if (test_save.energy != 50 || g->health.energy != 50) failed |= 1UL << 27;
    if (!(g->sounds & MM_SOUND_SAVE)) failed |= 1UL << 28;
    if (g->music != MUSIC_CRATERIA || (u32)musics[MUSIC_CRATERIA].body + musics[MUSIC_CRATERIA].size > SRAM_BASE ||
        (u32)musics[MUSIC_CRATERIA].opening + musics[MUSIC_CRATERIA].opening_size > SRAM_BASE) failed |= 1UL << 30;
    game_update(g, (MmInput){.aim_y = 1}); /* Still held. */
    if (g->player.crouching || g->animation != PLAYER_ANIM_FRONT_R) failed |= 1UL << 29;
    g->health.energy = g->health.energy_max;
    idle(g, 2);
    video_dump(g, 33);
    if (!game_change_room(g, ROOM_CRATERIA_18, (Vect2D_s16){108, 104}, -1)) return failed | 1UL << 31;
    idle(g, 20);
    if (!g->player.grounded || mm_pixel(g->player.y) != 112 || !g->platform_sprite) failed |= 1UL << 25;
    if (!game_change_room(g, ROOM_CRATERIA_17, (Vect2D_s16){40, 368}, -1)) return failed | 1UL << 31;
    idle(g, 30);
    if (g->camera.y <= 32 || g->camera.x) failed |= 1UL << 26;
    video_dump(g, 34);
    return failed;
}

/* The track of the room is on. Where the game saves it must be below the battery memory (ADR 0016). */
static bool plays(const Game *g, u16 track)
{
    return g->music == track && XGM2_isPlayingPCM(SOUND_PCM_CH1_MSK);
}

/* A ride on the elevator, to the end of its way in the next room; the scenes are the middle and the end of it. */
#define RIDE_LATE 2 /* Frames that may be late: the first ones of a room. */
static int ride(Game *g, bool down, u16 to, int scene)
{
    const RoomElevator *way = g->room->elevator;
    int frame, failed = 0, last;
    u32 start;
    u16 shown = 0;
    /* The other way does nothing. */
    game_update(g, (MmInput){.down_pressed = !down, .up_pressed = down, .aim_y = down ? -1 : 1});
    SYS_doVBlankProcess();
    if (g->ride || !g->platform_sprite) failed |= 1;
    g->player.crouching = 0;
    place(g, way->x - 20 + 7, way->y - 48); /* Off the middle: the platform takes her to it. */
    idle(g, 5);
    game_update(g, (MmInput){.down_pressed = down, .up_pressed = !down});
    SYS_doVBlankProcess();
    if (g->ride != MM_RIDE_LEAVING || mm_pixel(g->player.x) != way->x - 20 || g->animation != PLAYER_ANIM_FRONT_R) failed |= 2;
    for (frame = 0; frame < 500 && g->room_index != to; ++frame) {
        game_update(g, (MmInput){.axis = 1, .jump_pressed = 1, .shoot_pressed = 1, .shoot_held = 1}); /* None of it counts. */
        SYS_doVBlankProcess();
    }
    if (g->room_index != to || g->ride != MM_RIDE_ARRIVING || !g->room->elevator) return failed | 4;
    way = g->room->elevator;
    last = g->platform_y;
    start = vtimer;
    for (frame = 0; frame < 600 && g->ride; ++frame) {
        game_update(g, (MmInput){.aim_y = down ? 1 : -1}); /* The button may stay held. */
        SYS_doVBlankProcess();
        if (g->ride && (g->platform_y - last != (down ? MM_RIDE_SPEED : -MM_RIDE_SPEED))) failed |= 8;
        last = g->platform_y;
        shown |= 1 << g->platform_sprite->frameInd;
        if (frame == (down ? 200 : 40)) { video_dump(g, scene); start = vtimer - frame - 1; }
    }
    if (vtimer - start > (u32)frame + RIDE_LATE) failed |= 16;
    if ((g->platform_sprite->attribut >> 13 & 3) != PAL1 || smoke_color(16 + 7) != 0x08A || smoke_color(16 + 8) != (g->platform_sprite->frameInd ? 0xECC : 0x048)) failed |= 512;
    if (g->ride || !g->player.grounded || mm_pixel(g->player.y) != way->y - 48 || shown != 3) failed |= 32;
    if (frame != ((way->away > way->y ? way->away - way->y : way->y - way->away) * 2 + 2) / 3) failed |= 64;
    if (!room_loaded(g) || g->area != (down ? MM_MAP_BRINSTAR : MM_MAP_CRATERIA)) failed |= 128;
    for (frame = 0; frame < 20; ++frame) { game_update(g, (MmInput){.aim_y = down ? 1 : -1}); SYS_doVBlankProcess(); }
    if (!g->player.grounded || g->player.crouching || g->animation != PLAYER_ANIM_FRONT_R) failed |= 256;
    if (!plays(g, down ? MUSIC_BRINSTAR : MUSIC_CAVE)) failed |= 128; /* Up again, she has the Morph Ball and missiles. */
    if (down && (g->camera.x != 1280 || g->camera.y != 512)) failed |= 256;
    video_dump(g, scene + 1);
    game_update(g, (MmInput){.axis = 1});
    SYS_doVBlankProcess();
    if (g->animation == PLAYER_ANIM_FRONT_R || !g->player.vx) failed |= 512;
    return failed;
}

volatile u16 mm_smoke_watchers[7]; /* What failed, frames, fewest lines left, VInts missed, most bytes of DMA, the worst frame and drawings of the light. */

/* The faces and the eye of 9E9F: she has just taken the Morph Ball between the two lower faces, under the eye. */
static u16 watchers(Game *g)
{
    volatile u16 *out = mm_smoke_watchers;
    u16 failed = 0, frame, i;
    u16 left, bank = 0;
    out[2] = 224;
    if (g->faces[0].ticks || g->faces[1].ticks) failed |= 1;
    for (frame = 0; frame < 420; ++frame) {
        u32 start = vtimer;
        /* Runs and jumps to both sides of the pedestal, under the light. */
        game_update(g, (MmInput){.axis = mm_pixel(g->player.x) < 1080 ? 1 : mm_pixel(g->player.x) > 1130 ? -1 : g->player.facing_left ? -1 : 1,
                                 .jump_pressed = frame % 50 == 0, .jump_held = frame % 50 < 20, .shoot_pressed = frame % 24 == 0});
        left = vtimer > start ? 0 : scanlines_left();
        if (frame > 4 && frame != 151) { /* A capture before it takes longer than a frame. */
            if (left < out[2]) { out[2] = left; out[5] = frame; }
            if (DMA_getQueueTransferSize() > out[4]) out[4] = DMA_getQueueTransferSize();
        }
        SYS_doVBlankProcess();
        if (frame > 4 && frame != 151 && vtimer > start + 1) out[3] += vtimer - start - 1;
        if (g->eye_beam && g->eye_beam->frameInd != bank) { bank ^= 1; ++out[6]; }
        if (frame == 60 && (g->eye.state != MM_EYE_ACTIVE || !g->eye_beam || !g->eye_sprites[0] || !g->eye_sprites[1])) failed |= 2;
        if (frame == 150) {
            for (i = 2; i < 4; ++i)
                if (mm_face_drawing(&g->faces[i]) != 2 || !g->face_sprites[i] || !g->glow_sprites[i]) failed |= 4;
            video_dump(g, 70);
        }
    }
    out[1] = frame;
    if (out[3]) failed |= 8;
    /* Same camera X on the ground and in the air. Changing aim must not move the cave. */
    place(g, 1070, 656);
    idle(g, 40);
    for (i = 0; i < 18; ++i) {
        game_update(g, (MmInput){.jump_pressed = i == 0, .jump_held = TRUE});
        SYS_doVBlankProcess();
    }
    video_dump(g, 76);
    /* Away from it: no light, and the colors of the doors are back. */
    place(g, 1300, 656);
    idle(g, 90);
    if (g->eye.state != MM_EYE_WAITING || g->eye_beam || g->eye_sprites[0]) failed |= 16;
    for (i = 1; i < 16; ++i) /* 8 is the platform, that changes it. */
        if (i != 8 && (PAL_getColor(16 + i) & 0xEEE) != (g->room->palette_bg->data[i] & 0xEEE)) failed |= 32;
    /* The upper faces, from between them. */
    place(g, 1370, 600);
    for (i = 0; i < 3; ++i) { game_update(g, (MmInput){0}); SYS_doVBlankProcess(); }
    if (!g->faces[0].ticks || g->faces[1].ticks) failed |= 64;
    place(g, 1420, 600);
    idle(g, 80);
    if (mm_face_drawing(&g->faces[0]) != 2 || mm_face_drawing(&g->faces[1]) != 2) failed |= 128;
    video_dump(g, 71);
    return failed;
}

/* Down to Brinstar, the Morph Ball, the first missiles and back up. */
static u32 brinstar(Game *g)
{
    u32 failed;
    u16 free_memory;
    int i;
    if (!game_change_room(g, ROOM_CRATERIA_18, (Vect2D_s16){108, 112}, -1)) return 1UL << 31;
    idle(g, 20);
    free_memory = MEM_getFree();
    failed = ride(g, TRUE, ROOM_BRINSTAR_1, 35);
    if (g->room_index != ROOM_BRINSTAR_1) return failed | 1UL << 31;
    place(g, 1140, 656);
    idle(g, 30);
    video_dump(g, 37);
    if (g->glow.step >= 0 || mm_eye_drawing(&g->eye) != MM_EYE_CLOSED || g->eye.state) failed |= 1UL << 11; /* Nothing moves before it. */
    if (mm_has(&g->progress, MM_ITEM_MORPH_BALL) || !g->item_sprites[0]) failed |= 1UL << 11;
    for (i = 0; i < 120 && !mm_has(&g->progress, MM_ITEM_MORPH_BALL); ++i) { /* A jump onto its pedestal. */
        game_update(g, (MmInput){.axis = mm_pixel(g->player.x) > 1084 ? -1 : 0, .jump_pressed = i == 1, .jump_held = i < 20});
        SYS_doVBlankProcess();
    }
    if (!mm_has(&g->progress, MM_ITEM_MORPH_BALL) || g->item_sprites[0]) failed |= 1UL << 12;
    idle(g, ITEM_NAME_WAIT);
    mm_smoke_watchers[0] = watchers(g);
    if (mm_smoke_watchers[0]) mm_smoke_world_failure |= 4096;
    /* The right end of the corridor and the room past it. */
    place(g, 1950, 624);
    idle(g, 30);
    g->player.facing_left = FALSE;
    if (shoot_door(g, 1) < 0) failed |= 1UL << 13;
    idle(g, MM_DOOR_OPEN_TICKS);
    if (walk_through(g, 1) < 0 || g->room_index != ROOM_BRINSTAR_2 || !room_loaded(g)) return failed | 1UL << 14;
    idle(g, 30);
    video_dump(g, 38);
    /* Down through the four layers of blocks, over their two columns in the middle: she shoots the one under her in small jumps. */
    place(g, 108, 78);
    for (i = 0; i < 1500 && mm_pixel(g->player.y) < 288; ++i) {
        s16 x = mm_pixel(g->player.x);
        const MmBlock *blocks = g->room->blocks;
        u16 n;
        s8 axis = 0;
        for (n = 0; n < g->room->block_count; ++n) /* The nearest one that is left under her feet. */
            if (!g->broken_blocks[n] && blocks[n].box.top == mm_pixel(g->player.y) + 48 && (blocks[n].box.left == 112 || blocks[n].box.left == 128)) {
                if (g->player.grounded) axis = blocks[n].box.left + 8 > x + 24 ? 1 : blocks[n].box.left + 8 < x + 16 ? -1 : 0;
                break;
            }
        game_update(g, (MmInput){.axis = axis, .aim_y = !axis, .shoot_pressed = !axis && !(i & 7), .shoot_held = !axis && !(i & 7), .jump_pressed = !axis && i % 60 == 0,
                                 .jump_held = !axis && i % 60 < 12});
        SYS_doVBlankProcess();
    }
    if (mm_pixel(g->player.y) < 288) failed |= 1UL << 15;
    /* Down the hole on the right, and as a ball under the wall. */
    for (i = 0; i < 120 && mm_pixel(g->player.y) < 368; ++i) { game_update(g, (MmInput){.axis = mm_pixel(g->player.x) < 124 ? 1 : 0}); SYS_doVBlankProcess(); }
    idle(g, 20);
    video_dump(g, 39);
    for (i = 0; i < 2; ++i) {
        game_update(g, (MmInput){.down_pressed = 1, .aim_y = 1});
        SYS_doVBlankProcess();
        idle(g, 5);
    }
    for (i = 0; i < 120 && mm_pixel(g->player.x) > 40; ++i) { game_update(g, (MmInput){.axis = -1}); SYS_doVBlankProcess(); }
    if (!g->player.ball || mm_pixel(g->player.x) > 40 || mm_pixel(g->player.y) != 368) failed |= 1UL << 10;
    for (i = 0; i < 2; ++i) {
        game_update(g, (MmInput){.up_pressed = 1, .aim_y = -1});
        SYS_doVBlankProcess();
        idle(g, 12);
    }
    if (shoot_door(g, 2) < 0) failed |= 1UL << 16;
    idle(g, MM_DOOR_OPEN_TICKS);
    if (walk_through(g, -1) < 0 || g->room_index != ROOM_BRINSTAR_3 || !room_loaded(g)) return failed | 1UL << 17;
    idle(g, 30);
    video_dump(g, 40);
    place(g, 56, 96);
    game_update(g, (MmInput){0});
    if (g->weapon.missiles != 5 || g->weapon.missiles_max != 5) failed |= 1UL << 18;
    idle(g, ITEM_NAME_WAIT);
    if (!game_change_room(g, ROOM_BRINSTAR_1, (Vect2D_s16){1388, 656}, -1)) return failed | 1UL << 31;
    idle(g, 20);
    if (g->item_sprites[0]) failed |= 1UL << 19; /* The Morph Ball does not come back. */
    {
        static Pause pause;
        pause_open(&pause, g);
        SYS_doVBlankProcess();
        video_dump(g, 43);
        pause_close(&pause, g);
    }
    failed |= (u32)ride(g, FALSE, ROOM_CRATERIA_18, 41) << 20;
    if (g->room_index == ROOM_CRATERIA_18) {
        idle(g, 2);
        if (MEM_getFree() != free_memory) failed |= 1UL << 30;
    }
    return failed;
}

/* Reads PAL0 while the screen is on a line: the real colors there, whatever the interrupts did before it. */
static bool same_palette(u16 line, const u16 *colors, bool wet)
{
    u16 i, seen[16];
    vu16 *data = (vu16 *)VDP_DATA_PORT;
    while (GET_VCOUNTER != 1) ; /* A new frame. */
    while (GET_VCOUNTER != line) ;
    SYS_disableInts();
    *(vu32 *)VDP_CTRL_PORT = VDP_READ_CRAM_ADDR(0);
    for (i = 0; i < 16; ++i) seen[i] = *data & 0xEEE;
    SYS_enableInts();
    for (i = 0; i < 16; ++i) {
        u16 green = colors[i] >> 5 & 7, blue = colors[i] >> 9 & 7;
        if (wet) { green = green < 7 ? green + 1 : 7; blue = blue < 5 ? blue + 2 : 7; }
        if (seen[i] != ((colors[i] & 0xE) | green << 5 | blue << 9)) return FALSE;
    }
    return TRUE;
}

/* The colors change within a line of the surface, or under the status bar when the surface is above it. */
static bool surface_split(const Game *g)
{
    s16 line = g->room->water - g->camera.y;
    if (line < MM_HUD_ROWS * 8) line = MM_HUD_ROWS * 8;
    return same_palette(line - 4, g->room->palette_fg->data, FALSE) && same_palette(line + 1, g->room->palette_fg->data, TRUE);
}

/* Doors that still block. The solids of the world are only the ones near the picture, all of them blocking. */
static int closed_doors(const Game *g)
{
    int i, closed = 0;
    for (i = 0; i < g->door_lock_count; ++i) closed += mm_lock_solid(&g->door_locks[i]);
    return g->door_solid_count <= closed ? closed : -1;
}

static int room_transitions(Game *g)
{
    int failed = 0, trip, i;
    int px, py;
    u16 free_start;
    MmRect cap;
    for (i = 0; i < ROOM_COUNT; ++i)
        mm_smoke_memory[1 + i] = room_get(i)->tileset_fg->numTile + room_get(i)->tileset_bg->numTile;
    mm_smoke_memory[0] = game_room_tiles();
    for (i = 0; i < ROOM_COUNT; ++i) if (!game_room_fits_vram(room_get(i))) failed |= 32;
    /* The west door of the Landing Site leads to the 92B3 corridor: shut, its cap stops Samus
       before the strip; one beam opens it, then she crosses to the paired door's spawn. */
    place(g, 40, 624);
    idle(g, 40);
    cap = mm_door_cap(0, 608, ROOM_DOOR_FACING_RIGHT);
    for (i = 0; i < 90; ++i) { game_update(g, (MmInput){.axis = -1}); SYS_doVBlankProcess(); }
    if (g->door_locks[0].state != MM_DOOR_CLOSED || closed_doors(g) != 4 ||
        mm_pixel(g->player.x) + g->player.hitbox.left != cap.right) failed |= 1;
    if (shoot_door(g, 0) < 0) failed |= 1;
    /* Frame 1 as soon as the shot lands, then one shape every six ticks, then the open jamb.
       Depth grows towards the back, so the metal frame draws over Samus. */
    if (!door_art(g, 0) || g->door_sprites[0]->depth >= g->sprite->depth) failed |= 1024;
    idle(g, MM_DOOR_STEP_TICKS);
    if (g->door_locks[0].state != MM_DOOR_OPENING || !door_art(g, 0)) failed |= 1024;
    idle(g, MM_DOOR_STEP_TICKS);
    if (g->door_locks[0].state != MM_DOOR_OPENING || !door_art(g, 0)) failed |= 1024;
    idle(g, MM_DOOR_STEP_TICKS);
    if (!door_art(g, 0)) failed |= 1024;
    if (g->door_locks[0].state != MM_DOOR_OPEN || closed_doors(g) != 3) failed |= 1;
    for (i = g->door_lock_count; i < MM_ROOM_MAX_DOORS; ++i)
        if (g->door_sprites[i]) failed |= 1024;
    if (walk_through(g, -1) < 0 || g->room != room_get(ROOM_CRATERIA_3)) failed |= 2;
    px = mm_pixel(g->player.x); py = mm_pixel(g->player.y);
    if (!room_loaded(g) || px != 1216 || py != 112 || g->door_locks[1].state != MM_DOOR_OPEN ||
        closed_doors(g) != 1 || !door_art(g, 1) ||
        g->enemies.count != 7) failed |= 2;
    /* Back east through the paired door, arriving in the Landing Site's upper west strip. */
    if (!reopen(g, 1, 1) || walk_through(g, 1) < 0 || g->room != room_get(ROOM_CRATERIA_1)) failed |= 2;
    px = mm_pixel(g->player.x); py = mm_pixel(g->player.y);
    if (px != 24 || py != 624) failed |= 2;
    place(g, 2210, 368);
    idle(g, 30);
    free_start = MEM_getFree();
    mm_smoke_memory[3] = free_start;
    for (trip = 0; trip < 3; ++trip) {
        if (trip == 0) {
            /* East door: shut, its cap stops Samus; a beam opens it after the 18-tick animation. */
            cap = mm_door_cap(2272, 352, ROOM_DOOR_FACING_LEFT);
            for (i = 0; i < 90; ++i) { game_update(g, (MmInput){.axis = 1}); SYS_doVBlankProcess(); }
            if (g->door_locks[2].state != MM_DOOR_CLOSED ||
                mm_pixel(g->player.x) + g->player.hitbox.right != cap.left) failed |= 512;
            if (g->door_prompt) failed |= 2048; /* A shut door has no text. */
            if (shoot_door(g, 2) < 0) failed |= 512;
            if (!door_art(g, 2)) failed |= 1024;
            idle(g, MM_DOOR_OPEN_TICKS);
            if (g->door_locks[2].state != MM_DOOR_OPEN || !door_art(g, 2)) failed |= 512;
            if (g->door_prompt) failed |= 2048;
        } else if (!reopen(g, 2, 1)) failed |= 512;
        /* East door: Samus emerges in Crateria 2 facing the way she was walking, and the
           paired door there is already open. */
        if (walk_through(g, 1) < 0 || g->room != room_get(ROOM_CRATERIA_2)) return failed | 4;
        idle(g, 40);
        px = mm_pixel(g->player.x); py = mm_pixel(g->player.y);
        if (!room_loaded(g) || g->player.facing_left || !g->player.grounded ||
            px != 24 || py + g->player.hitbox.bottom != 160 || g->camera.x != 0) failed |= 4;
        if (g->door_locks[0].state != MM_DOOR_CLOSED || closed_doors(g) != 1 ||
            !door_art(g, 0)) failed |= 128;
        /* Crateria 2 has a single door, so the other cap sprites must stay hidden. */
        for (i = g->door_lock_count; i < MM_ROOM_MAX_DOORS; ++i)
            if (g->door_sprites[i]) failed |= 1024;
        /* And back through Crateria 2's west door, now walking left. */
        if (!reopen(g, 0, -1) || walk_through(g, -1) < 0 || g->room != room_get(ROOM_CRATERIA_1)) return failed | 8;
        idle(g, 40);
        px = mm_pixel(g->player.x); py = mm_pixel(g->player.y);
        if (!room_loaded(g) || !g->player.facing_left || !g->player.grounded ||
            px != 2240 || py + g->player.hitbox.bottom != 416) failed |= 16;
        if (g->door_locks[2].state != MM_DOOR_CLOSED || closed_doors(g) != 4 ||
            !door_art(g, 2) || !door_art(g, 3)) failed |= 256;
        mm_smoke_memory[4 + trip] = MEM_getFree();
        if (MEM_getFree() != free_start) failed |= 64;
    }
    /* Lower west door: the route to the 92FD shaft. Shut, its cap stops Samus;
       a beam opens it and she crosses to the paired door's spawn. */
    place(g, 40, 1136);
    idle(g, 40);
    cap = mm_door_cap(0, 1120, ROOM_DOOR_FACING_RIGHT);
    for (i = 0; i < 90; ++i) { game_update(g, (MmInput){.axis = -1}); SYS_doVBlankProcess(); }
    if (g->door_locks[1].state != MM_DOOR_CLOSED ||
        mm_pixel(g->player.x) + g->player.hitbox.left != cap.right) failed |= 2;
    if (shoot_door(g, 1) < 0) failed |= 2;
    idle(g, MM_DOOR_OPEN_TICKS);
    if (g->door_locks[1].state != MM_DOOR_OPEN) failed |= 2;
    if (walk_through(g, -1) < 0 || g->room != room_get(ROOM_CRATERIA_4)) failed |= 2;
    px = mm_pixel(g->player.x); py = mm_pixel(g->player.y);
    if (!room_loaded(g) || px != 1216 || py != 112 || g->door_locks[1].state != MM_DOOR_OPEN ||
        closed_doors(g) != 6 || !door_art(g, 1) ||
        g->enemies.count != 16) failed |= 2;
    /* Back through the lower route to the Landing Site.
       The final walk below starts from the spawn, so return to Crateria 1 first. */
    if (!reopen(g, 1, 1) || walk_through(g, 1) < 0 || g->room != room_get(ROOM_CRATERIA_1)) failed |= 2;
    px = mm_pixel(g->player.x); py = mm_pixel(g->player.y);
    if (px != 24 || py != 1136) failed |= 2;
    /* The floor under the tower is full of bomb blocks, as in the original: walking stops there. */
    place(g, 1600, 1184);
    idle(g, 30);
    for (i = 0; i < 120; ++i) { game_update(g, (MmInput){.axis = 1}); SYS_doVBlankProcess(); }
    if (mm_pixel(g->player.x) + g->player.hitbox.right != 1696) failed |= 4096;
    /* Past them, along the floor to the lower east door (3), which now connects to Crateria 5 (95D4). */
    place(g, 1900, 1184);
    idle(g, 30);
    for (i = 0; i < 300; ++i) { game_update(g, (MmInput){.axis = 1}); SYS_doVBlankProcess(); }
    cap = mm_door_cap(2272, 1120, ROOM_DOOR_FACING_LEFT);
    if (g->door_locks[3].state != MM_DOOR_CLOSED || g->door_prompt ||
        mm_pixel(g->player.x) + g->player.hitbox.right != cap.left) failed |= 4096;
    if (shoot_door(g, 3) < 0) failed |= 4096;
    idle(g, MM_DOOR_OPEN_TICKS);
    if (g->door_locks[3].state != MM_DOOR_OPEN) failed |= 4096;
    if (walk_through(g, 1) < 0 || g->room != room_get(ROOM_CRATERIA_5)) failed |= 4096;
    px = mm_pixel(g->player.x); py = mm_pixel(g->player.y);
    if (!room_loaded(g) || px != 24 || py != 112 || g->door_locks[0].state != MM_DOOR_OPEN) failed |= 4096;
    /* Across Crateria 5 to its east door (1), which leads to Crateria 7 (948C). */
    for (i = 0; i < 180; ++i) { game_update(g, (MmInput){.axis = 1}); SYS_doVBlankProcess(); }
    cap = mm_door_cap(224, 96, ROOM_DOOR_FACING_LEFT);
    if (g->door_locks[1].state != MM_DOOR_CLOSED || g->door_prompt ||
        mm_pixel(g->player.x) + g->player.hitbox.right != cap.left) failed |= 4096;
    if (shoot_door(g, 1) < 0) failed |= 4096;
    idle(g, MM_DOOR_OPEN_TICKS);
    if (walk_through(g, 1) < 0 || g->room != room_get(ROOM_CRATERIA_7)) return failed | 4096;
    idle(g, 40);
    px = mm_pixel(g->player.x); py = mm_pixel(g->player.y);
    if (!room_loaded(g) || px != 24 || !g->player.grounded || g->door_locks[0].state != MM_DOOR_CLOSED) failed |= 4096;
    /* The walk below is about the room, not its enemies: they are checked at the end. */
    for (i = 0; i < g->enemies.count; ++i) g->enemies.enemies[i].active = 0;
    /* The 2x2 shot block in the floor: it holds Samus until a beam from a jump, aimed down, breaks it.
       She then falls into the shaft and lands on its first platform. */
    place(g, 364, 150);
    idle(g, 40);
    if (!g->player.grounded || mm_pixel(g->player.y) + g->player.hitbox.bottom != 208) failed |= 4096;
    if (g->camera.y || g->shaft_open) failed |= 4096;
    for (i = 0; i < 20; ++i) {
        game_update(g, (MmInput){.jump_pressed = i == 0, .jump_held = 1});
        SYS_doVBlankProcess();
    }
    for (i = 0; i < 90; ++i) {
        int previous_y = g->camera.y;
        game_update(g, (MmInput){.aim_y = 1, .shoot_pressed = i == 0, .shoot_held = i == 0});
        SYS_doVBlankProcess();
        if (g->camera.y - previous_y > MM_CAMERA_STEP) failed |= 4096;
    }
    if (!g->player.grounded || mm_pixel(g->player.y) + g->player.hitbox.bottom != 320) failed |= 4096;
    if (!g->shaft_open || g->camera.x != 256 || g->camera.y <= 0) failed |= 4096;
    /* The floor door (2) closes the bottom of the shaft; open, it leads to a room (962A) not built yet. */
    place(g, 364, 660);
    idle(g, 40);
    cap = mm_door_cap(352, 720, ROOM_DOOR_FACING_UP);
    if (g->door_locks[2].state != MM_DOOR_CLOSED || !g->player.grounded ||
        mm_pixel(g->player.y) + g->player.hitbox.bottom != cap.top) failed |= 4096;
    for (i = 0; i < 16; ++i) {
        game_update(g, (MmInput){.jump_pressed = i == 0, .jump_held = 1});
        SYS_doVBlankProcess();
    }
    for (i = 0; i < 120; ++i) {
        game_update(g, (MmInput){.aim_y = 1, .shoot_pressed = i == 0, .shoot_held = i == 0});
        SYS_doVBlankProcess();
    }
    if (g->door_locks[2].state != MM_DOOR_OPEN || g->room != room_get(ROOM_CRATERIA_7) || !g->door_prompt ||
        strcmp(g->door_prompt, "SALA AINDA EM CONSTRUCAO") ||
        mm_pixel(g->player.y) + g->player.hitbox.bottom > g->room->map_height) failed |= 8192;
    /* Its east door (1) leads to Crateria 8 (95FF). */
    place(g, 690, 112);
    idle(g, 40);
    if (shoot_door(g, 1) < 0) failed |= 4096;
    idle(g, MM_DOOR_OPEN_TICKS);
    if (g->door_locks[1].state != MM_DOOR_OPEN) failed |= 4096;
    if (walk_through(g, 1) < 0 || g->room != room_get(ROOM_CRATERIA_8)) return failed | 4096;
    idle(g, 40);
    if (!room_loaded(g) || mm_pixel(g->player.x) != 24 || !g->player.grounded ||
        g->door_locks[0].state != MM_DOOR_CLOSED || !g->item_sprites[0]) failed |= 4096;
    /* Onto the pillar: the missile tank, collected once. */
    place(g, 224, 100);
    idle(g, 60);
    if (!mm_item_collected(&g->progress, 10) || g->item_sprites[0]) failed |= 8192;
    { /* Off the pillar and down through the water to the bottom of the pit, without losing a frame. */
        u32 missed = 0;
        bool splash = FALSE, bubbles = FALSE;
        if (g->player.wet || !surface_split(g)) failed |= 16384;
        SYS_doVBlankProcess(); /* From here on, whole frames. */
        for (i = 0; i < 300; ++i) {
            u32 start = vtimer;
            u16 k;
            game_update(g, (MmInput){.axis = i < 60 ? 1 : 0, .shoot_pressed = !(i & 15)});
            for (k = 0; k < MM_EFFECT_MAX; ++k) if (g->effect_sprites[k]) {
                if (g->effects.effects[k].kind == MM_EFFECT_SPLASH) splash = TRUE;
                if (g->effects.effects[k].kind == MM_EFFECT_BUBBLES) bubbles = TRUE;
            }
            SYS_doVBlankProcess();
            if (vtimer > start + 1) missed += vtimer - start - 1;
        }
        if (missed || !g->player.grounded || mm_pixel(g->player.y) < 380 || !g->player.submerged || !splash || !bubbles ||
            !surface_split(g)) failed |= 16384;
        { /* The pause has PAL0 for itself, and the water comes back after it. */
            static Pause pause;
            pause_open(&pause, g);
            for (i = 0; i < 3; ++i) SYS_doVBlankProcess();
            if (!same_palette(20, g->room->palette_fg->data, FALSE) || !same_palette(150, g->room->palette_fg->data, FALSE)) failed |= 16384;
            pause_close(&pause, g);
            game_update(g, (MmInput){0});
            SYS_doVBlankProcess();
            if (!surface_split(g) || !room_loaded(g)) failed |= 16384;
        }
    }
    /* The room beyond the east door (93FE) is not built. Enter and leave the strip: draw and clear the text. */
    place(g, 430, 112);
    idle(g, 40);
    if (shoot_door(g, 1) < 0) failed |= 4096;
    idle(g, MM_DOOR_OPEN_TICKS);
    for (trip = 0; trip < 3; ++trip) {
        for (i = 0; i < 90; ++i) { game_update(g, (MmInput){.axis = 1}); SYS_doVBlankProcess(); }
        if (g->room != room_get(ROOM_CRATERIA_8) || !g->door_prompt ||
            strcmp(g->door_prompt, "SALA AINDA EM CONSTRUCAO") ||
            mm_pixel(g->player.x) + g->player.hitbox.right != 512 ||
            VDP_getReg(18) != MM_HUD_MESSAGE_ROW + 1) failed |= 8192;
        idle(g, 130);
        if (g->door_prompt_ticks || !g->door_prompt || VDP_getReg(18) != MM_HUD_ROWS) failed |= 8192;
        for (i = 0; i < 24; ++i) { game_update(g, (MmInput){.axis = -1}); SYS_doVBlankProcess(); }
        if (g->door_prompt || g->room != room_get(ROOM_CRATERIA_8) ||
            VDP_getReg(18) != MM_HUD_ROWS) failed |= 8192;
    }
    /* The two shafts, dry again, and their enemies, with Samus among them: all drawn, no frame lost. */
    for (trip = 0; trip < 2; ++trip) {
        const room_def *room = room_get(trip ? ROOM_CRATERIA_7 : ROOM_CRATERIA_6);
        u32 missed = 0;
        int drawn = 0;
        if (!game_change_room(g, trip ? ROOM_CRATERIA_7 : ROOM_CRATERIA_6, room->player_initial_pos, -1) ||
            g->enemies.count != 4 || g->world.water || !same_palette(20, room->palette_fg->data, FALSE) ||
            !same_palette(200, room->palette_fg->data, FALSE)) return failed | 16384;
        place(g, trip ? 220 : 300, trip ? 140 : 110);
        for (i = 0; i < 300; ++i) {
            u32 start = vtimer;
            g->health.energy = 99;
            game_update(g, (MmInput){0});
            SYS_doVBlankProcess();
            if (i > 10 && vtimer > start + 1) missed += vtimer - start - 1;
        }
        for (i = 0; i < g->enemies.count; ++i) if (g->enemy_sprites[i]) ++drawn;
        if (missed || !drawn) failed |= 16384;
        /* Identical walk in the dry shaft (6) and on the wet floor (7). */
        place(g, room->player_initial_pos.x, room->player_initial_pos.y);
        idle(g, 45);
        {
            int steps = 0, k;
            for (i = 0; i < 45; ++i) {
                game_update(g, (MmInput){.axis = 1});
                SYS_doVBlankProcess();
                for (k = 0; k < MM_EFFECT_MAX; ++k)
                    if (g->effect_sprites[k] && g->effects.effects[k].kind == MM_EFFECT_STEP) ++steps;
            }
            if (!!steps != trip) failed |= 16384;
        }
    }
    mm_smoke_memory[7] = MEM_getLargestFreeBlock();
    return failed;
}

__attribute__((noinline, used, externally_visible)) void mm_smoke_video_ready(void)
{
    __asm__ volatile ("nop");
}

static void video_dump(Game *g, int scene)
{
    vu32 *control = (vu32 *)VDP_CTRL_PORT;
    vu16 *data = (vu16 *)VDP_DATA_PORT;
    int i, chunk;
    SYS_disableInts();
    VDP_setAutoInc(2);
    *control = VDP_READ_CRAM_ADDR(0);
    for (i = 0; i < 64; ++i) mm_smoke_video_header[i] = *data;
    mm_smoke_video_header[64] = VDP_getBGAAddress();
    mm_smoke_video_header[65] = VDP_getBGBAddress();
    mm_smoke_video_header[66] = VDP_getPlaneWidth();
    mm_smoke_video_header[67] = VDP_getPlaneHeight();
    mm_smoke_video_header[68] = g->camera.x;
    mm_smoke_video_header[69] = g->camera.y;
    mm_smoke_video_header[70] = VDP_getSpriteListAddress();
    mm_smoke_video_header[71] = scene;
    mm_smoke_video_header[72] = VDP_getHScrollTableAddress();
    *control = VDP_READ_VSRAM_ADDR(0);
    mm_smoke_video_header[73] = *data;
    mm_smoke_video_header[74] = *data;
    /* Window table (a multiple of 0x800 in H32) with its row count in the low bits. */
    mm_smoke_video_header[75] = VDP_getWindowAddress() | (VDP_getReg(18) & 0x1F);
    for (chunk = 0; chunk < 8; ++chunk) {
        *control = VDP_READ_VRAM_ADDR((u32)chunk * 8192);
        for (i = 0; i < 4096; ++i) mm_smoke_video[i] = *data;
        mm_smoke_video_chunk = chunk;
        mm_smoke_video_ready();
    }
    SYS_enableInts();
}

static void room_video(Game *g)
{
    static const s16 views[][2] = {{1024, 976}, {0, 1024}, {2048, 1024},
                                  {0, 512}, {2048, 256}, {1664, 1024},
                                  {0, 1024}, {2048, 1024}, {256, 1024},
                                  {0, 1024}, {2048, 1024}};
    int scene;
    MmDoorLock saved_locks[MM_ROOM_MAX_DOORS];
    memcpy(saved_locks, g->door_locks, sizeof saved_locks);
    for (scene = 0; scene < 11; ++scene) {
        place(g, views[scene][0] + 108, views[scene][1] + 84);
        if ((scene >= 6 && scene < 8) || scene >= 9) {
            int door = 3;
            g->door_locks[door].state = MM_DOOR_OPEN;
            g->door_locks[door].ticks = 0;
            place(g, 2270, 1136);
            g->player.facing_left = scene >= 9;
        }
        if (scene == 8) {
            mm_enemy_pool_init(&g->enemies);
            mm_enemy_spawn(&g->enemies, MM_ENEMY_ZOOMER, 400, 1216, MM_CRAWL_FLOOR_RIGHT);
        }
        mm_weapon_init(&g->weapon);
        /* Load all newly visible rows/columns, then finish sprite DMA. */
        game_update(g, (MmInput){0});
        SYS_doVBlankProcess();
        game_update(g, (MmInput){0});
        SYS_doVBlankProcess();
        if (!scene) {
            int tick, drops = 0;
            idle(g, 45);
            for (tick = 0; tick < 60; ++tick) {
                game_update(g, (MmInput){.axis = 1});
                SYS_doVBlankProcess();
                if (g->drawn_frame == 3 && g->player.grounded) break;
            }
            for (tick = 0; tick < 5; ++tick) {
                game_update(g, (MmInput){.axis = 1});
                SYS_doVBlankProcess();
            }
            for (tick = 0; tick < MM_EFFECT_MAX; ++tick)
                if (g->effect_sprites[tick] && g->effects.effects[tick].kind == MM_EFFECT_STEP) ++drops;
            if (drops < 2) mm_smoke_enemy_failure |= 32768;
        }
        video_dump(g, scene);
    }
    memcpy(g->door_locks, saved_locks, sizeof saved_locks);
}
__attribute__((noinline, used, externally_visible)) void mm_smoke_begin(void)
{
    __asm__ volatile ("nop");
}

static bool part(u32 group)
{
    return !mm_smoke_part || (mm_smoke_part & group);
}

__attribute__((noinline, used, externally_visible)) void mm_smoke_finish(void)
{
    while (1) SYS_doVBlankProcess();
}

static int beam_motion(void)
{
    unsigned char *air = test_tiles;
    MmWorld world = {air, plain(32), 32, 32, 0, 0, NULL, 0};
    MmBody b;
    MmWeapon w;
    MmCamera camera = {0, 0};
    int side, diagonal, t;
    memset(air, 1, 32 * 32);
    mm_body_init(&b, 108, 88, (MmRect){8, 8, 32, 48});
    for (side = 0; side < 2; ++side) for (diagonal = 0; diagonal < 2; ++diagonal) {
        int x = 128 * MM_UNIT, y = 112 * MM_UNIT;
        b.aim = diagonal ? MM_AIM_DIAG_UP : MM_AIM_FORWARD;
        b.facing_left = side;
        mm_weapon_init(&w);
        for (t = 0; t < 16; ++t) {
            int speed = (diagonal ? 699 : 1040) + t * 16;
            int vx = side ? -speed : speed, vy = diagonal ? -speed : 0;
            mm_weapon_tick(&w, &world, &b, (MmInput){.shoot_held = t == 0}, camera, 20, 24);
            x += vx; y += vy;
            if (!w.beams[0].active || w.beams[0].vx != vx || w.beams[0].vy != vy ||
                w.beams[0].x != x || w.beams[0].y != y) return 1;
        }
    }
    return 0;
}

/* Controlled collision fixture: production simulation, sprite streaming and VBlank on the ROM.
   Timing comes from cached original RAM; the room's actual walls are covered separately. */
static int wall_jump_animation(Game *g)
{
    MmWorld saved_world = g->world;
    MmBody saved_player = g->player;
    int side, y, frame, failed = 0;
    for (side = 0; side < 2; ++side) {
        int wall = side ? 48 : 16;
        memset(test_tiles, 1, sizeof test_tiles);
        for (y = 0; y < 30; ++y) test_tiles[y * 64 + wall] = 0;
        memset(test_tiles + 30 * 64, 0, 64 * 2);
        g->world = (MmWorld){test_tiles, plain(64), 64, 32, 0, 0, NULL, 0};
        place(g, side ? 359 : 121, 144);
        g->player.spin_jumping = 1; g->player.pose = MM_POSE_SPIN;
        mm_weapon_init(&g->weapon);
        for (frame = 0; frame < (int)(sizeof reference_wall_frames / sizeof *reference_wall_frames); ++frame) {
            int original = reference_wall_frames[frame];
            u16 row = (original < 2 ? PLAYER_ANIM_WALL_KICK_R : PLAYER_ANIM_SPIN_R) + side;
            game_update(g, (MmInput){.axis = side ? -1 : 1,
                        .jump_pressed = frame == 0, .jump_held = 1});
            SYS_doVBlankProcess();
            if (g->player.vx != (side ? -1 : 1) * reference_wall_speeds[frame] ||
                (!frame && (g->player.x != (side ? 359 : 121) * MM_UNIT || g->player.y != 144 * MM_UNIT)) ||
                g->player.hitbox.bottom - g->player.hitbox.top != (frame ? 38 : 24) ||
                g->player.grounded || g->player.pose != MM_POSE_WALL_KICK ||
                g->animation != row || g->sprite->animInd != row ||
                g->sprite->frameInd != (original < 2 ? original : original - 2)) failed = 1;
        }
        /* Shooting interrupts the kick and must restore the ordinary automatic pose handling. */
        game_update(g, (MmInput){.shoot_pressed = 1, .shoot_held = 1, .jump_held = 1});
        SYS_doVBlankProcess();
        if (g->player.spin_jumping || g->player.pose == MM_POSE_WALL_KICK ||
            (g->animation & ~1) != PLAYER_ANIM_FALL_SHOOT_R) failed = 1;
        idle(g, 200);
        if (!g->player.grounded || g->player.pose != MM_POSE_GROUND) failed = 1;
    }
    g->world = saved_world; g->player = saved_player;
    mm_weapon_init(&g->weapon);
    return failed;
}

/* Real falling/landing simulation and streamed E6/E7 frames, timed from original RAM. */
static int shooting_landings(Game *g)
{
    MmWorld saved_world = g->world;
    MmBody saved_player = g->player;
    int side, frame, failed = 0;
    memset(test_tiles, 1, sizeof test_tiles);
    memset(test_tiles + 30 * 64, 0, 64 * 2);
    g->world = (MmWorld){test_tiles, plain(64), 64, 32, 0, 0, NULL, 0};
    for (side = 0; side < 2; ++side) {
        place(g, 200, 180);
        g->player.facing_left = side;
        g->player.pose = MM_POSE_FALL; g->player.falling = 1;
        mm_weapon_init(&g->weapon);
        for (frame = 0; frame < 100 && !g->player.grounded; ++frame) {
            game_update(g, (MmInput){.shoot_held = 1});
            SYS_doVBlankProcess();
        }
        if (!g->player.grounded) failed = 1;
        for (frame = 0; frame < (int)(sizeof reference_land_shoot_frames / sizeof *reference_land_shoot_frames); ++frame) {
            if (g->player.pose != MM_POSE_LAND || g->animation != PLAYER_ANIM_LAND_SHOOT_R + side ||
                g->sprite->animInd != g->animation || g->sprite->frameInd != reference_land_shoot_frames[frame]) failed = 1;
            game_update(g, (MmInput){.shoot_held = 1});
            SYS_doVBlankProcess();
        }
        if (g->player.pose != MM_POSE_GROUND || g->animation != PLAYER_ANIM_STAND_R + side) failed = 1;
        /* Aiming keeps its cannon direction, and movement cancels the landing normally. */
        g->player.pose = MM_POSE_LAND; g->player.pose_timer = MM_LAND_TICKS;
        game_update(g, (MmInput){.shoot_held = 1, .aim_y = -1});
        SYS_doVBlankProcess();
        if (g->animation != PLAYER_ANIM_AIM_UP_R + side) failed = 1;
        game_update(g, (MmInput){.shoot_held = 1, .axis = side ? -1 : 1});
        SYS_doVBlankProcess();
        if (g->player.pose == MM_POSE_LAND || g->animation != PLAYER_ANIM_WALK_SHOOT_R + side) failed = 1;
    }
    g->world = saved_world; g->player = saved_player;
    mm_weapon_init(&g->weapon);
    return failed;
}

static int moonwalk(Game *g)
{
    MmWorld saved_world = g->world;
    MmBody saved_player = g->player;
    /* The jump trajectory can cross an enemy in the real room: park the pool. */
    int saved_enemy_count = g->enemies.count;
    int side, frame, failed = 0;
    memset(test_tiles, 1, sizeof test_tiles); memset(test_tiles + 30 * 64, 0, 64 * 2);
    g->world = (MmWorld){test_tiles, plain(64), 64, 32, 0, 0, NULL, 0};
    g->enemies.count = 0;
    for (side = 0; side < 2; ++side) {
        int direction = side ? 1 : -1;
        place(g, 200, 192);
        mm_weapon_init(&g->weapon);
        game_update(g, (MmInput){0}); SYS_doVBlankProcess();
        g->player.facing_left = side;
        for (frame = 0; frame < (int)(sizeof reference_moonwalk / sizeof *reference_moonwalk); ++frame) {
            game_update(g, (MmInput){.axis = direction, .shoot_held = 1});
            SYS_doVBlankProcess();
            if (g->player.x != 200 * MM_UNIT + direction * reference_moonwalk[frame][0] ||
                g->player.facing_left != side || !g->player.moonwalk_ticks ||
                g->animation != PLAYER_ANIM_MOONWALK_R + side ||
                g->sprite->frameInd != reference_moonwalk[frame][1]) failed = 1;
        }
        /* Diagonal moonwalk (3.3.6): poses 75-78 keep the frontal cycle; Y/Z and
           up/down with direction select the diagonal strips on screen. */
        for (frame = 0; frame < 20; ++frame) {
            MmInput in = {.axis = direction, .shoot_held = 1};
            int row;
            if (frame < 10) { in.aim_diagonal = -1; row = PLAYER_ANIM_MOONWALK_AIM_UP_R + side; }
            else { in.aim_y = 1; row = PLAYER_ANIM_MOONWALK_AIM_DOWN_R + side; }
            game_update(g, in);
            SYS_doVBlankProcess();
            if (!g->player.moonwalk_ticks || g->animation != row ||
                g->sprite->frameInd != (g->player.moonwalk_ticks - 1) / MM_MOONWALK_FRAME_TICKS) failed = 1;
        }
        game_update(g, (MmInput){.axis = direction}); SYS_doVBlankProcess();
        if (g->player.moonwalk_ticks || !g->player.turn_pose_ticks) failed = 1;
        idle(g, 15);
        /* Jump from the frontal moonwalk (3.3.7): normal jump with the BF/C0
           turn pose on the old facing; the shot does not suppress it. The exit
           above turned Samus around, so facing is set again explicitly. */
        g->player.facing_left = side;
        for (frame = 0; frame < 3; ++frame) {
            game_update(g, (MmInput){.axis = direction, .shoot_held = 1});
            SYS_doVBlankProcess();
        }
        if (!g->player.moonwalk_ticks) failed = 1;
        game_update(g, (MmInput){.axis = direction, .shoot_held = 1, .jump_held = 1, .jump_pressed = 1});
        SYS_doVBlankProcess();
        if (g->player.spin_jumping || !g->player.moonwalk_jump) failed = 1;
        for (frame = 0; frame < MM_TURN_POSE_TICKS; ++frame) {
            int row = (g->player.grounded ? PLAYER_ANIM_TURN_R : PLAYER_ANIM_TURN_AIR_R) + side;
            if (g->animation != row) failed = 1;
            if (g->sprite->frameInd != (MM_TURN_POSE_TICKS - g->player.turn_pose_ticks) / 2) failed = 1;
            game_update(g, (MmInput){.axis = direction, .shoot_held = 1, .jump_held = 1});
            SYS_doVBlankProcess();
        }
        /* Wait for the landing: 15 idle ticks are not enough for a full jump. */
        for (frame = 0; frame < 200 && !g->player.grounded; ++frame) {
            game_update(g, (MmInput){.jump_held = 1});
            SYS_doVBlankProcess();
        }
        if (!g->player.grounded) failed = 1;
        idle(g, 15);
    }
    g->world = saved_world; g->player = saved_player; g->enemies.count = saved_enemy_count;
    mm_weapon_init(&g->weapon);
    return failed;
}

static int turns(Game *g)
{
    int side, air, t, failed = 0;
    for (side = 0; side < 2; ++side) for (air = 0; air < 2; ++air) {
        int seen = 0;
        g->player.facing_left = side;
        if (air) {
            for (t = 0; t < 12; ++t) {
                game_update(g, (MmInput){.jump_pressed = t == 0, .jump_held = 1});
                SYS_doVBlankProcess();
            }
        }
        for (t = 0; t < MM_TURN_POSE_TICKS; ++t) {
            game_update(g, (MmInput){.axis = side ? 1 : -1, .jump_held = 1});
            if (g->player.turn_pose_ticks) {
                if (g->animation != (air ? PLAYER_ANIM_TURN_AIR_R : PLAYER_ANIM_TURN_R) + side ||
                    g->sprite->frameInd != (MM_TURN_POSE_TICKS - g->player.turn_pose_ticks) / 2) failed = 1;
                seen |= 1 << g->sprite->frameInd;
            }
            SYS_doVBlankProcess();
        }
        /* Return to rest, ready for the next turn. */
        for (t = 0; t < 100; ++t) {
            game_update(g, (MmInput){0});
            SYS_doVBlankProcess();
        }
        if (seen != 7 || !g->player.grounded || g->player.turn_pose_ticks) failed = 1;
    }
    return failed;
}

/* Window plane entry at cell (x, y), read back through the VDP. */
static u16 window_cell(u16 x, u16 y)
{
    vu32 *control = (vu32 *)VDP_CTRL_PORT;
    vu16 *data = (vu16 *)VDP_DATA_PORT;
    u16 value;
    SYS_disableInts();
    VDP_setAutoInc(2);
    *control = VDP_READ_VRAM_ADDR((u32)VDP_getWindowAddress() + ((y << windowWidthSft) + x) * 2);
    value = *data;
    SYS_enableInts();
    return value;
}

/* No sprite writes over the bar's tiles, the last ones before theirs; the lit cell is the one Samus is in, with
   the room in 15 and the walls in 12. */
static int hud_tiles_intact(const Game *g)
{
    u16 i, ok = 1, here = g->map_node ? MM_HUD_MAP_ROOM + world_map_walls[g->area][g->map_row][g->map_column] : MM_HUD_MAP_ROOM;
    SYS_disableInts();
    VDP_setAutoInc(2);
    *(vu32 *)VDP_CTRL_PORT = VDP_READ_VRAM_ADDR((u32)g->hud_tile * 32);
    for (i = 0; i < MM_HUD_TILE_COUNT * 8; ++i) {
        u32 pixels = *(vu32 *)VDP_DATA_PORT, expected = hud_tiles.tiles[i];
        if (i / 8 == MM_HUD_MAP_HERE) {
            u16 k;
            for (k = 0, expected = 0; k < 32; k += 4)
                expected |= (u32)((hud_tiles.tiles[here * 8 + (i & 7)] >> k & 15) == 4 ? 15 : (hud_tiles.tiles[here * 8 + (i & 7)] >> k & 15) == 3 ? 12 : 1) << k;
        }
        if (pixels != expected) ok = 0;
    }
    SYS_enableInts();
    return ok;
}

/* Etapa 7.1: the window shows the status bar the core lays out, over the sprites, in PAL2. */
static int hud_on_screen(const Game *g)
{
    u8 cells[MM_HUD_ICON_ROWS][MM_HUD_COLUMNS];
    MmHudState state = {g->health.energy, g->health.energy_max, g->weapon.missiles, g->weapon.missiles_max,
                        g->weapon.supers, g->weapon.supers_max, g->weapon.selected};
    u16 x, y;
    mm_hud_cells(&state, cells);
    for (y = 0; y < MM_HUD_ICON_ROWS; ++y)
        for (x = 0; x < MM_HUD_COLUMNS; ++x)
            if ((x < MM_HUD_MAP_COLUMN || x >= MM_HUD_MAP_COLUMN + MM_MINIMAP_COLUMNS || y < MM_HUD_MAP_ROW) &&
                window_cell(x, y) != TILE_ATTR_FULL(PAL0, TRUE, FALSE, FALSE, g->hud_tile + cells[y][x]))
                return 0;
    if (!hud_tiles_intact(g)) return 0;
    /* The mini-map holds every explored cell around Samus; hers blinks. */
    if (g->map_node) {
        u8 map[MM_MINIMAP_ROWS][MM_MINIMAP_COLUMNS];
        mm_minimap(world_map_walls[g->area], g->explored[g->area], game_map_revealed(g), g->map_column, g->map_row, map);
        if (!mm_map_explored(g->explored[g->area], g->map_column, g->map_row)) return 0;
        for (y = 0; y < MM_MINIMAP_ROWS; ++y)
            for (x = 0; x < MM_MINIMAP_COLUMNS; ++x) {
                u16 cell = window_cell(MM_HUD_MAP_COLUMN + x, MM_HUD_MAP_ROW + y) - TILE_ATTR_FULL(PAL0, TRUE, FALSE, FALSE, g->hud_tile);
                if (x == 2 && y == 1 && g->map_blink ? cell != MM_HUD_MAP_HERE + TILE_ATTR(PAL1, FALSE, FALSE, FALSE) : cell != map[y][x]) return 0;
            }
    }
    return 1;
}


/* The bar's tiles, colors and first frame; then its message row carries the door prompt. */
static int hud_status(const Game *g)
{
    int failed = 0, i;
    if (g->hud_tile + MM_HUD_TILE_COUNT != TILE_FONT_INDEX - spriteVramSize ||
        !game_room_fits_vram(g->room)) failed |= 1;
    /* The bar borrows the suit's colors; the shots' PAL3 keeps all 16 (the ship's tones too). */
    for (i = 0; i < 16; ++i)
        if (smoke_color(32 + i) != pal_samus_power_suit.data[i] || smoke_color(48 + i) != beam_sprite.palette->data[i])
            failed |= 2;
    if (!hud_on_screen(g) || window_cell(MM_HUD_ENERGY_DIGITS_COLUMN, 3) !=
        TILE_ATTR_FULL(PAL0, TRUE, FALSE, FALSE, g->hud_tile + MM_HUD_DIGIT0 + 9) ||
        window_cell(MM_HUD_MISSILE_COLUMN, 1) != TILE_ATTR_FULL(PAL0, TRUE, FALSE, FALSE, g->hud_tile + MM_HUD_BLANK) ||
        window_cell(MM_HUD_SUPER_COLUMN, 1) != TILE_ATTR_FULL(PAL0, TRUE, FALSE, FALSE, g->hud_tile + MM_HUD_BLANK))
        failed |= 4;
    /* Opaque message row, and the sprites stay under the high-priority bar. */
    if (window_cell(0, MM_HUD_MESSAGE_ROW) != TILE_ATTR_FULL(PAL0, TRUE, FALSE, FALSE, g->hud_tile + MM_HUD_BLANK) ||
        (g->sprite->attribut & TILE_ATTR_PRIORITY_MASK) || (g->door_sprites[0]->attribut & TILE_ATTR_PRIORITY_MASK) ||
        (g->beam_sprites[0]->attribut & TILE_ATTR_PRIORITY_MASK)) failed |= 8;
    return failed;
}

/* Etapa 4.3.2: the ROM wiring of missiles and supers. START cycles the weapon (skipping the
   empty super bin), the missile sheet replaces the beam PAL3 while it is selected or in flight,
   the 16x16 frame follows the direction, ammo drops on a press, a missile opens a blue door,
   and ammo plus selection survive the room change. */
/* CRAM reads also touch the VDP control latch and must not race VBlank DMA. */
static u16 smoke_color(u16 index)
{
    u16 color;
    SYS_disableInts();
    color = PAL_getColor(index);
    SYS_enableInts();
    return color;
}

static int missile_weapon(Game *g)
{
    int failed = 0, i;
    MmBeam *shot;
    Sprite *sprite;
    /* Reset the lower west door shut for this check: the route test left it open.
       Stand clear of the cap: firing flush against it would spawn the missile inside the door. */
    g->door_locks[1].state = MM_DOOR_CLOSED;
    g->door_locks[1].ticks = 0;
    if (!game_change_room(g, ROOM_CRATERIA_1, room_crateria_1.player_initial_pos, -1)) return 1;
    SYS_doVBlankProcess();
    mm_weapon_init(&g->weapon);
    place(g, 80, 1136);
    idle(g, 30);
    g->player.facing_left = TRUE;
    g->player.turn_pose_ticks = 0;
    /* START: beam -> missile, skipping the empty super bin. */
    game_update(g, (MmInput){.weapon_pressed = 1});
    SYS_doVBlankProcess();
    if (g->weapon.selected != MM_WEAPON_MISSILE || g->weapon.missiles != MM_START_MISSILES ||
        smoke_color(49) != missile_sprite.palette->data[1]) failed = 1;
    /* B2: the missile palette must not overwrite the ship tones in PAL3 10..15. */
    for (i = 10; i < 16; ++i)
        if (smoke_color(48 + i) != beam_sprite.palette->data[i]) failed = 1;
    for (i = 14; i < 16; ++i)
        if (smoke_color(48 + i) != missile_sprite.palette->data[i]) failed = 1;
    /* 7.1: the lit missile icon. */
    if (!hud_on_screen(g) || g->hud_cells[1][MM_HUD_MISSILE_COLUMN] != MM_HUD_MISSILE_ON)
        mm_smoke_hud_failure |= 16;
    /* One press fires one missile, without advancing on its spawn tick. */
    game_update(g, (MmInput){.shoot_pressed = 1, .shoot_held = 1});
    SYS_doVBlankProcess();
    shot = &g->weapon.beams[0];
    sprite = g->beam_sprites[0];
    if (!g->weapon.fired || g->weapon.fired_kind != MM_WEAPON_MISSILE ||
        g->weapon.missiles != MM_START_MISSILES - 1 || !shot->active ||
        shot->kind != MM_SHOT_MISSILE || shot->vx != -MM_SHOT_START_SPEED || shot->vy ||
        !sprite || SPR_getVisibility(sprite) != AUTO_FAST || sprite->definition != &missile_sprite ||
        sprite->frameInd != 3) failed = 1;
    game_update(g, (MmInput){0});
    SYS_doVBlankProcess();
    if (shot->vx != -(MM_SHOT_START_SPEED + MM_MISSILE_ACCEL)) failed = 1;
    /* Let it reach the cap: the blue lock opens on the missile hit. */
    for (i = 0; i < 60 && g->door_locks[1].state == MM_DOOR_CLOSED; ++i) {
        game_update(g, (MmInput){0});
        SYS_doVBlankProcess();
    }
    if (g->door_locks[1].state != MM_DOOR_OPENING || shot->active || !shot->impact_ticks) failed = 1;
    idle(g, MM_DOOR_OPEN_TICKS);
    if (g->door_locks[1].state != MM_DOOR_OPEN) failed = 1;
    /* Granting a super lets the next START select it; frame 11 is the left-facing super. */
    g->weapon.supers = 1;
    game_update(g, (MmInput){.weapon_pressed = 1});
    SYS_doVBlankProcess();
    if (g->weapon.selected != MM_WEAPON_SUPER) failed = 1;
    if (!hud_on_screen(g) || g->hud_cells[1][MM_HUD_SUPER_COLUMN] != MM_HUD_SUPER_ON ||
        g->hud_cells[3][MM_HUD_MISSILE_COUNT_COLUMN + 2] != MM_HUD_DIGIT0 + MM_START_MISSILES - 1)
        mm_smoke_hud_failure |= 16;
    game_update(g, (MmInput){.shoot_pressed = 1, .shoot_held = 1});
    SYS_doVBlankProcess();
    shot = &g->weapon.beams[0];
    if (!g->weapon.fired || g->weapon.fired_kind != MM_WEAPON_SUPER || g->weapon.supers ||
        !shot->active || shot->kind != MM_SHOT_SUPER || shot->vx != -MM_SHOT_START_SPEED ||
        g->beam_sprites[0]->definition != &missile_sprite || g->beam_sprites[0]->frameInd != 11 ||
        /* The empty bin auto-deselects, but the shot on screen keeps the missile palette. */
        g->weapon.selected != MM_WEAPON_BEAM ||
        smoke_color(49) != missile_sprite.palette->data[1]) failed = 1;
    {
        int frame, slot, blast = 0, shook = 0; /* Its own explosion, bigger than a missile's: every drawing shows, and the screen shakes. */
        MmCamera still = g->camera;
        for (frame = 0; frame < 90; ++frame) {
            idle(g, 1);
            if (g->shake == 30) shook |= 1;
            if (g->shake && (g->shake & 2)) shook |= 2;
            if (g->camera.x != still.x || g->camera.y != still.y) failed = 1;
            for (slot = 0; slot < MM_EFFECT_MAX; ++slot)
                if (g->effect_sprites[slot] && g->effect_sprites[slot]->definition == &super_explosion_sprite) blast |= 1 << g->effect_sprites[slot]->frameInd;
        }
        if (blast != 63 || shook != 3 || g->shake) failed = 1;
    }
    if (shot->active || smoke_color(49) != beam_sprite.palette->data[1]) failed = 1;
    /* Select missiles again and carry the remaining four through a room change. */
    game_update(g, (MmInput){.weapon_pressed = 1});
    SYS_doVBlankProcess();
    if (g->weapon.selected != MM_WEAPON_MISSILE) failed = 1;
    if (!game_change_room(g, ROOM_CRATERIA_2, room_crateria_2.player_initial_pos, -1)) failed = 1;
    SYS_doVBlankProcess();
    if (g->weapon.missiles != MM_START_MISSILES - 1 || g->weapon.selected != MM_WEAPON_MISSILE ||
        g->weapon.beams[0].active || g->weapon.beams[0].impact_ticks ||
        smoke_color(49) != missile_sprite.palette->data[1]) failed = 1;
    /* After the fade-in of the new room: same bar, same colors. A frame running out may have put the bar off. */
    while (g->hud_wait) idle(g, 1);
    if (!hud_on_screen(g) || smoke_color(32 + 6) != pal_samus_power_suit.data[6]) mm_smoke_hud_failure |= 32;
    return failed;
}

/* Etapa 5.2: an enemy on screen owns a sprite with its art, in PAL1, at its simulated position. */
static int enemy_drawn(const Game *g, int i)
{
    static const struct { const SpriteDefinition *art, *wall; s16 x, y, wall_x, wall_y; } kinds[MM_ENEMY_KIND_COUNT] = {
        {NULL, NULL, 0, 0, 0, 0},
        {&zoomer_sprite, &zoomer_wall_sprite, ZOOMER_DRAW_X, ZOOMER_DRAW_Y, ZOOMER_DRAW_X, ZOOMER_DRAW_Y},
        {&skree_sprite, NULL, SKREE_DRAW_X, SKREE_DRAW_Y, 0, 0},
        {&ripper_sprite, NULL, RIPPER_DRAW_X, RIPPER_DRAW_Y, 0, 0},
        {&alcoon_sprite, NULL, ALCOON_DRAW_X, ALCOON_DRAW_Y, 0, 0},
        {&waver_sprite, NULL, WAVER_DRAW_X, WAVER_DRAW_Y, 0, 0},
        {&maw_sprite, NULL, MAW_DRAW, MAW_DRAW, 0, 0}
    };
    const MmEnemy *e = &g->enemies.enemies[i];
    const Sprite *s = g->enemy_sprites[i];
    int crawls = kinds[e->kind].wall != NULL, wall = crawls && e->back < MM_BACK_DOWN;
    return s && s->definition == (wall ? kinds[e->kind].wall : kinds[e->kind].art) && s->visibility &&
        s->x == mm_pixel(e->x) - g->camera.x - (wall ? kinds[e->kind].wall_x : kinds[e->kind].x) + 0x80 &&
        s->y == mm_pixel(e->y) + e->sink - g->camera.y - (wall ? kinds[e->kind].wall_y : kinds[e->kind].y) + 0x80 &&
        (s->attribut >> 13 & 3) == PAL1 && !(s->attribut & TILE_ATTR_VFLIP_MASK) ==
            !(e->kind == MM_ENEMY_MAW ? e->back >= 3 && e->back <= 5 : crawls && e->back == MM_BACK_DOWN);
}

static int enemy_in_view(const Game *g, int i)
{
    MmRect r = mm_enemy_rect(&g->enemies.enemies[i]);
    if (g->enemies.enemies[i].kind == MM_ENEMY_ALCOON && g->enemies.enemies[i].state == MM_ALCOON_WAIT) return 0; /* Inside the ground. */
    return g->enemies.enemies[i].active && r.right > g->camera.x && r.left < g->camera.x + 256 &&
        r.bottom > g->camera.y && r.top < g->camera.y + 224;
}

static void count_sprites(void);

static u16 vram_word(u16 address)
{
    u16 value;
    SYS_disableInts();
    *(vu32 *)VDP_CTRL_PORT = VDP_READ_VRAM_ADDR((u32)address);
    value = *(vu16 *)VDP_DATA_PORT;
    SYS_enableInts();
    return value;
}

/* The rain comes before the sprites of the engine, falls 6 px a tick, goes sideways at one of the speeds of the
   original and never leaves its tiles; no other room has it. */
static int rain_falls(Game *g)
{
    u16 first = TILE_USER_INDEX + room_crateria_1.tileset_fg->numTile + room_crateria_1.tileset_bg->numTile;
    int frame, i, count, last, failed = 0, sideways = 0;
    static s16 x[64], y[64];
    if (!game_change_room(g, ROOM_CRATERIA_1, (Vect2D_s16){1133, 1064}, -1)) return 1;
    if (!vram_holds(&rain_tiles, first)) failed = 1;
    for (frame = 0; frame < 120; ++frame) {
        idle(g, 1);
        i = count = last = 0;
        do {
            const VDPSprite *s = &vdpSpriteCache[i];
            u16 tile = s->attribut & TILE_INDEX_MASK;
            int dx = s->x - x[i], dy = s->y - y[i];
            if (tile >= first + rain_tiles.numTile) { last = 1; continue; } /* One of the engine's: its tiles are above the room's. */
            if (last) failed = 1; /* The rain goes in front. */
            ++count;
            if (vram_word(VDP_SPRITE_TABLE + i * 8) != (u16)s->y || vram_word(VDP_SPRITE_TABLE + i * 8 + 6) != (u16)s->x ||
                tile + 16 > first + rain_tiles.numTile || (s->attribut & TILE_ATTR_PRIORITY_MASK)) failed = 1;
            if (frame) {
                if (dy != 6 && dy != 6 - 224) failed = 1;
                if (dx > 100) dx -= 290;
                if (dx < -100) dx += 290;
                if ((dx != 4 && dx != -4 && dx != 6 && dx != -6) || (sideways && dx != sideways)) failed = 1;
                sideways = dx;
            }
            x[i] = s->x; y[i] = s->y;
        } while ((i = vdpSpriteCache[i].link) != 0);
        if (count != 35) failed = 1;
    }
    if (!game_change_room(g, ROOM_CRATERIA_3, room_crateria_3.player_initial_pos, -1)) return 1;
    idle(g, 2);
    for (i = 0; (i = vdpSpriteCache[i].link) != 0;) if (i >= 29) failed = 1;
    return failed;
}

/* The sky of the Landing Site while the camera climbs the whole room and comes back: every row on screen is
   the one of that height, twice across the plane, and each line drifts with its band. */
static int sky_follows(Game *g)
{
    int frame, row, i, failed = 0;
    u16 base = TILE_ATTR_FULL(PAL1, FALSE, FALSE, FALSE, TILE_USER_INDEX + room_crateria_1.tileset_fg->numTile), drift;
    if (!game_change_room(g, ROOM_CRATERIA_1, (Vect2D_s16){1133, 1064}, -1)) return 1;
    for (frame = 0; frame < 320; ++frame) {
        int y = frame < 160 ? 1064 - frame * 6 : 104 + (frame - 160) * 6;
        place(g, 1000, y);
        game_update(g, (MmInput){0});
        SYS_doVBlankProcess();
        if (frame % 20) continue;
        for (row = g->camera.y >> 3; row <= (g->camera.y + 223) >> 3; ++row)
            for (i = 0; i < 64; i += 13)
                if (vram_word(VDP_getBGBAddress() + ((row & 31) * 64 + i) * 2) !=
                    (u16)(base + room_crateria_1.sky->tilemap[row * 32 + (i & 31)])) failed = 1;
    }
    place(g, 1133, 1064);
    idle(g, 2);
    drift = vram_word(VDP_getHScrollTableAddress() + (1040 - g->camera.y) * 4 + 2); /* A slow band. */
    idle(g, 64);
    if (((drift - vram_word(VDP_getHScrollTableAddress() + (1040 - g->camera.y) * 4 + 2)) & 0x3FF) != 32 ||
        (s16)vram_word(VDP_getHScrollTableAddress() + 100 * 4) != -g->camera.x) failed = 1;
    /* Low in the room the clouds flash in time, and settle. */
    if (!game_change_room(g, ROOM_CRATERIA_1, (Vect2D_s16){1133, 1064}, -1)) return 1;
    for (frame = 0, i = 0; frame < 300; ++frame) {
        idle(g, 1);
        if (smoke_color(16 + 7) == 0xEEE) ++i; /* The three brightest ticks of each of the two. */
    }
    if (i != 6 || smoke_color(16 + 7) != room_crateria_1.palette_bg->data[7]) failed = 1;
    return failed;
}

/* The enemies the original puts in Crateria 3 and 4: Samus visits each one, and everything on screen is
   drawn. Off screen they own no sprite. */
static int cave_enemies(Game *g)
{
    static const u8 rooms[2] = {ROOM_CRATERIA_3, ROOM_CRATERIA_4}, counts[2] = {7, 16};
    int r, i, j, frame, failed = 0, kinds = 0;
    for (r = 0; r < 2; ++r) {
        if (!game_change_room(g, rooms[r], room_get(rooms[r])->player_initial_pos, -1)) return 1;
        if (g->enemies.count != counts[r]) return 1;
        for (i = 0; i < g->enemies.count; ++i) {
            const MmEnemy *e = &g->enemies.enemies[i];
            mm_health_init(&g->health);
            place(g, mm_pixel(e->x) + (e->x > 1000 * MM_UNIT ? -80 : 60), mm_pixel(e->y) - 20);
            for (frame = 0; frame < 16; ++frame) { game_update(g, (MmInput){0}); count_sprites(); SYS_doVBlankProcess(); }
            if (!enemy_in_view(g, i)) failed = 1;
            for (j = 0; j < g->enemies.count; ++j) {
                if (enemy_in_view(g, j)) { if (!enemy_drawn(g, j)) failed = 1; else kinds |= 1 << g->enemies.enemies[j].kind; }
                else if (g->enemies.enemies[j].x > (g->camera.x + 300) * MM_UNIT && g->enemy_sprites[j]) failed = 1;
            }
            if (smoke_color(16 + 15) != (g->room->palette_bg->data[15] & 0xEEE)) failed = 1;
        }
    }
    mm_health_init(&g->health);
    return failed || kinds != (1 << MM_ENEMY_ZOOMER | 1 << MM_ENEMY_SKREE | 1 << MM_ENEMY_RIPPER | 1 << MM_ENEMY_WAVER | 1 << MM_ENEMY_MAW);
}

/* The Yapping Maw over the middle of Crateria 3 catches Samus: its chain is drawn, she can shoot but not
   walk away, loses no energy, and is free again later. */
static int maw_attack(Game *g)
{
    MmEnemy *e;
    int frame, i, k, failed = 0, held = 0, walked = 0, shots = 0, released = 0, shown = 0;
    if (!game_change_room(g, ROOM_CRATERIA_3, (Vect2D_s16){0x1F8 + 40, 0x38 + 30}, -1)) return 1;
    for (k = 0; k < g->enemies.count; ++k) if (g->enemies.enemies[k].home_x == (0x1F8 - 16) * MM_UNIT) break;
    e = &g->enemies.enemies[k];
    if (k == g->enemies.count || e->kind != MM_ENEMY_MAW) return 1;
    for (i = 0; i < 3; ++i) g->enemies.enemies[i].active = 0; /* The Wavers. */
    mm_health_init(&g->health);
    for (frame = 0; frame < 300; ++frame) {
        if (!held) place(g, 0x1F8 + 40, 0x38 + 30);
        game_update(g, (MmInput){.axis = 1, .shoot_pressed = frame % 20 == 0, .shoot_held = frame % 20 == 0});
        count_sprites();
        if (g->held) {
            ++held;
            if (mm_pixel(g->player.x) > 0x1F8 + 80) ++walked;
            for (i = 0; i < MM_BEAM_COUNT; ++i) shots |= g->weapon.beams[i].active;
        } else if (held) released = 1;
        if (enemy_in_view(g, k) && ++shown > 12) { /* Its sprites come one a frame. */
            if (!enemy_drawn(g, k)) failed = 1;
            for (i = 0; i < MAW_PARTS; ++i) if (!g->maw_sprites[2 * MAW_PARTS + i]) failed = 1;
        }
        SYS_doVBlankProcess();
    }
    if (held <= MM_MAW_COOL_TICKS || walked || !shots || !released || g->health.energy != 99) failed = 1;
    if (!game_change_room(g, ROOM_CRATERIA_1, room_crateria_1.player_initial_pos, -1)) return 1;
    for (i = 0; i < MAW_ROOM_MAX * MAW_PARTS; ++i) if (g->maw_sprites[i]) failed = 1;
    mm_health_init(&g->health);
    return failed;
}

/* Etapa 5.2: an Alcoon of Crateria 2 has no sprite inside its pillar, comes out, spits fireballs that are
   drawn and hurt Samus, and gives every sprite back when she leaves. */
static int alcoon_attack(Game *g)
{
    MmEnemy *e = &g->enemies.enemies[0];
    int frame, i, failed = 0, states = 0, drawn = 0, hurt = 0;
    if (!game_change_room(g, ROOM_CRATERIA_2, (Vect2D_s16){40, 112}, -1)) return 1;
    if (g->enemies.count != 3 || e->kind != MM_ENEMY_ALCOON || e->state != MM_ALCOON_WAIT) return 1;
    e->damage = 0;
    for (frame = 0; frame < 400; ++frame) {
        if (!hurt && g->health.energy < 99) hurt = g->health.energy == 99 - MM_FIREBALL_DAMAGE ? 1 : -1;
        mm_health_init(&g->health);
        place(g, 58, 112);
        game_update(g, (MmInput){0});
        count_sprites();
        states |= 1 << e->state;
        /* The second one is too far to notice her. */
        if ((frame && !enemy_drawn(g, 0)) || g->enemies.enemies[1].state != MM_ALCOON_WAIT || g->enemy_sprites[1]) failed = 1;
        for (i = 0; i < MM_FIREBALL_MAX; ++i) {
            const MmFireball *f = &g->enemies.fireballs[i];
            const Sprite *s = g->fireball_sprites[i];
            if (!f->active != !s) failed = 1;
            else if (s && s->x == mm_pixel(f->x) - g->camera.x - MM_FIREBALL_RADIUS + 0x80 &&
                     s->y == mm_pixel(f->y) - g->camera.y - MM_FIREBALL_RADIUS + 0x80) ++drawn;
        }
        SYS_doVBlankProcess();
    }
    if (hurt != 1 || drawn < 15 || states != (1 << MM_ALCOON_RISE | 1 << MM_ALCOON_FALL | 1 << MM_ALCOON_WALK | 1 << MM_ALCOON_SPIT)) failed = 1;
    if (!game_change_room(g, ROOM_CRATERIA_1, room_crateria_1.player_initial_pos, -1)) return 1;
    for (i = 0; i < MM_FIREBALL_MAX; ++i) if (g->fireball_sprites[i] || g->enemies.fireballs[i].active) failed = 1;
    mm_health_init(&g->health);
    return failed;
}

/* Etapa 5.1: the placeholder walker runs on the target through game_update, falls to the floor,
   walks right into a wall and turns around. */
static int enemy_walker(Game *g)
{
    unsigned char *tiles = test_tiles;
    MmWorld saved_world = g->world;
    MmBody saved_player = g->player;
    MmEnemy *e;
    int i, failed = 0;
    memset(tiles, 1, 32 * 16);
    for (i = 0; i < 32; ++i) tiles[12 * 32 + i] = 0;
    for (i = 9; i < 12; ++i) tiles[i * 32 + 24] = 0;
    g->world = (MmWorld){tiles, plain(32), 32, 16, 0, 0, NULL, 0};
    place(g, 100, 48);
    mm_weapon_init(&g->weapon);
    mm_enemy_pool_init(&g->enemies);
    idle(g, 1); /* The camera reaches the fixture, so the walker is on screen from its first tick. */
    if (mm_enemy_spawn(&g->enemies, MM_ENEMY_WALKER, 40, 60, 0) != 0) failed = 1;
    g->enemies.enemies[0].damage = 0; /* It walks past Samus. */
    for (i = 0; i < 320; ++i) {
        game_update(g, (MmInput){0});
        SYS_doVBlankProcess();
    }
    e = &g->enemies.enemies[0];
    if (g->enemies.count != 1 || !e->active || !e->grounded || mm_pixel(e->y) != 80 ||
        !e->facing_left || mm_pixel(e->x) >= 176 || e->age < 320) failed = 1;
    g->world = saved_world;
    g->player = saved_player;
    mm_enemy_pool_init(&g->enemies);
    mm_weapon_init(&g->weapon);
    return failed;
}

static void put_save_byte(u16 at, u8 value)
{
    SYS_disableInts();
    SRAM_enable();
    SRAM_writeByte(at, value);
    SRAM_disable();
    SYS_enableInts();
}

static bool plane_black(void)
{
    u16 i;
    for (i = 0; i < 64; ++i) if (smoke_color(i) & 0xEEE) return FALSE;
    return TRUE;
}

/* A second of the title: the map of each part of the scene is one of its drawings, and they change. */
static bool title_moved;
static void idle_title(void)
{
    int frame;
    u16 last = 0;
    title_moved = FALSE;
    for (frame = 0; frame < 60; ++frame) {
        u16 cell;
        title_step();
        SYS_doVBlankProcess();
        cell = vram_word(VDP_getPlaneAddress(BG_B, title_parts[0].x + 1, title_parts[0].y + 4));
        if (frame && cell != last) title_moved = TRUE;
        last = cell;
    }
}

/* Etapa 8.3: the end of the game, its menu, the title and a game from the save, then a new one. Every
   turn gives back all the memory it took. */
static int dying(Game *g)
{
    static Death death;
    int frame, yellow = 0, pieces = 0, failed = 0;
    bool right = !g->player.facing_left;
    death_open(&death, g);
    if (!death.body || !death.pieces || !SPR_isInitialized() || smoke_color(0) || smoke_color(16 + 5) ||
        smoke_color(32 + 6) != pal_samus_power_suit.data[6] ||
        ((death.body->attribut & TILE_ATTR_HFLIP_MASK) != 0) != right) failed = 1;
    for (frame = 0; !death_step(&death) && frame < 400; ++frame) {
        SYS_doVBlankProcess();
        if (smoke_color(32 + 6) == RGB3_3_3_TO_VDPCOLOR(7, 7, 0)) ++yellow;
        if (death.pieces->visibility) pieces |= 1 << death.pieces->frameInd;
    }
    if (frame != 16 + 60 + 135 || yellow != 15 || pieces != 31 || smoke_color(0) != 0xEEE) failed = 1;
    death_close(&death);
    return failed || SPR_isInitialized() || !plane_black();
}

/* The sound test: walks both lists around, plays and stops every music, and a long effect. */
static int sound_test_fails(void)
{
    static SoundTest test;
    int i, failed = 0;
    sound_test_open(&test);
    for (i = 0; i < MUSIC_COUNT; ++i) {
        int wait;
        if (sound_test_step(&test, BUTTON_A) || test.choice[0] != i) failed = 1;
        for (wait = 0; wait < 10; ++wait) { SYS_doVBlankProcess(); sound_test_step(&test, 0); }
        if (!XGM2_isPlayingPCM(SOUND_PCM_CH1_MSK)) failed = 1;
        sound_test_step(&test, BUTTON_B);
        for (wait = 0; wait < 10; ++wait) { SYS_doVBlankProcess(); sound_test_step(&test, 0); }
        if (XGM2_isPlayingPCM(SOUND_PCM_CH1_MSK)) failed = 1;
        sound_test_step(&test, BUTTON_RIGHT);
    }
    if (test.choice[0]) failed = 1; /* Back at the first. */
    sound_test_step(&test, BUTTON_DOWN);
    sound_test_step(&test, BUTTON_LEFT);
    if (test.row != 1 || test.choice[1] != sound_test_effects - 1) failed = 1;
    /* Held since before the screen opened, it does nothing; held for 36 frames, it counts once and then at 24, 30 and 36. */
    for (i = 0; i < 8; ++i) if (sound_test_buttons(&test, BUTTON_A)) failed = 1;
    sound_test_buttons(&test, 0);
    for (i = 0; i <= 36; ++i) sound_test_step(&test, sound_test_buttons(&test, BUTTON_RIGHT));
    if (test.choice[1] != 3) failed = 1;
    if (!sound_test_step(&test, BUTTON_START)) failed = 1;
    screen_close(FALSE);
    return failed || !plane_black();
}

static int after_death(Game *g)
{
    Menu menu;
    int failed = 0, turn, frames;
    u16 free_memory = MEM_getFree();
    memset(&test_save, 0, sizeof test_save);
    test_save.progress.collected = 1; test_save.progress.abilities = 1 << MM_ITEM_MORPH_BALL | 1 << MM_ITEM_VARIA | MM_CRATERIA_MAP;
    test_save.energy = test_save.energy_max = 299; test_save.missiles = test_save.missiles_max = 15; test_save.supers = test_save.supers_max = 5; test_save.station = MM_STATION_SHIP;
    test_save.explored[MM_MAP_CRATERIA][0] = 0x80;
    for (turn = 0; turn < 2; ++turn) {
        if (turn) game_end(g);
        else if (dying(g)) failed = 1;
        if (SPR_isInitialized() || !plane_black()) failed = 1;
        game_over_open(&menu, TRUE);
        PAL_waitFadeCompletion();
        SYS_doVBlankProcess(); /* The last colors reach the VDP. */
        if (menu.count != 2 || smoke_color(3) != menu_colors[3] || menu_step(&menu, BUTTON_DOWN) != -1 ||
            menu_step(&menu, BUTTON_B) != -1 || menu_step(&menu, BUTTON_START) != 1) failed = 1;
        screen_close(FALSE);
        title_open(FALSE);
        SYS_doVBlankProcess();
        for (frames = 1; !title_step(); ++frames) SYS_doVBlankProcess();
        idle_title();
        if (frames != 79 || smoke_color(4) != title_colors[4] || !title_moved || !XGM2_isPlayingPCM(SOUND_PCM_CH1_MSK)) failed = 1;
        if (smoke_color(16 + 1) != title_lettering.palette->data[1]) failed = 1;
        screen_close(TRUE);
        if (!XGM2_isPlayingPCM(SOUND_PCM_CH1_MSK)) failed = 1; /* It goes on in the next screen. */
        if (sound_test_fails()) failed = 1;
        if (!plane_black()) failed = 1;
        if (!turn) {
            if (!game_continue(g, &test_save)) return 1;
            idle(g, 40);
            if (g->over || g->room_index != ROOM_CRATERIA_1 || !g->player.grounded || mm_pixel(g->player.x) != 1133 || mm_pixel(g->player.y) != 1064 ||
                g->health.energy != 299 || g->health.energy_max != 299 || g->weapon.missiles != 15 || g->weapon.supers != 5 ||
                g->weapon.supers_max != 5 || !mm_has(&g->progress, MM_ITEM_VARIA) || g->progress.collected != 1 ||
                !(g->progress.abilities & MM_CRATERIA_MAP) || g->explored[MM_MAP_CRATERIA][0] != 0x80 || !hud_on_screen(g) ||
                smoke_color(32 + 6) != pal_samus_varia_suit.data[6]) failed = 1;
        }
    }
    if (!game_init(g, ROOM_CRATERIA_1)) return 1;
    if (g->progress.abilities & MM_CRATERIA_MAP) failed = 1;
    if (g->health.energy != 99 || g->health.energy_max != 99 || g->weapon.missiles_max || g->progress.collected || g->explored[MM_MAP_CRATERIA][0] ||
        g->player.x != 1133 * MM_UNIT || g->enemies.count != g->room->enemy_spawn_count || MEM_getFree() != free_memory) failed = 1;
    return failed;
}

/* Etapa 5.3: contact damage on the real room. A touch removes Zoomer damage, throws Samus with
   the knockback velocity and invulnerability; the throw survives the stun even holding the way
   back, the same touch during invulnerability costs nothing, and a lethal touch ends the
   room at the entrance with full energy. */
static int contact_damage(Game *g)
{
    int failed = 0, i, x_hit, y_hit;
    MmEnemy *e;
    if (g->room_index != ROOM_CRATERIA_1) {
        if (!game_change_room(g, ROOM_CRATERIA_1, room_crateria_1.player_initial_pos, -1)) return 16;
        SYS_doVBlankProcess();
    }
    i = ensure_zoomer(g);
    if (i < 0) return 16;
    mm_health_init(&g->health);
    mm_weapon_init(&g->weapon);
    place(g, 256, 1176);
    idle(g, 40);
    if (!g->player.grounded) failed |= 16;
    e = &g->enemies.enemies[i];
    e->active = 1; e->damage = 5; e->health = 15;
    e->x = (mm_pixel(g->player.x) + 5) * MM_UNIT; e->y = 1216 * MM_UNIT;
    e->vx = e->vy = 0; e->grounded = 1; e->flat = e->far = e->sink = e->gap = 0; e->facing_left = 0;
    game_update(g, (MmInput){0});
    SYS_doVBlankProcess();
    if (g->sounds != MM_SOUND_HURT) failed |= 16;
    if (g->health.energy != 94 || g->health.invulnerable != MM_HIT_INVULNERABLE_TICKS ||
        g->health.stun != MM_HIT_STUN_TICKS || g->player.stun != MM_HIT_STUN_TICKS ||
        g->player.vx != MM_HIT_KNOCK_VX || g->player.vy != MM_HIT_KNOCK_VY ||
        g->player.grounded) failed |= 16;
    x_hit = g->player.x; y_hit = g->player.y;
    for (i = 0; i < MM_HIT_STUN_TICKS; ++i) {
        game_update(g, (MmInput){.axis = -1});
        SYS_doVBlankProcess();
    }
    if (g->health.energy != 94 || g->player.x < x_hit + 8 * MM_UNIT || g->player.y >= y_hit) failed |= 32;
    /* Touching again inside the invulnerability costs nothing. */
    for (i = 0; i < 5; ++i) {
        e->active = 1; e->damage = 5; e->health = 15;
        e->x = (mm_pixel(g->player.x) + 5) * MM_UNIT;
        e->y = (mm_pixel(g->player.y) + g->player.hitbox.top + 8) * MM_UNIT;
        e->vx = e->vy = 0; e->grounded = 1; e->flat = e->far = e->sink = e->gap = 0; e->facing_left = 0;
        game_update(g, (MmInput){0});
        SYS_doVBlankProcess();
    }
    if (g->health.energy != 94) failed |= 32;
    /* The invulnerability is spent with the enemy cleared away; the next touch hurts again,
       this time from the right, throwing Samus left. */
    e->active = 0;
    for (i = 0; i < 70; ++i) {
        game_update(g, (MmInput){0});
        SYS_doVBlankProcess();
    }
    if (g->health.energy != 94) failed |= 32;
    idle(g, 40);
    if (!g->player.grounded) failed |= 16;
    e->active = 1; e->damage = 5; e->health = 15;
    e->x = (mm_pixel(g->player.x) + 19) * MM_UNIT; e->y = 1216 * MM_UNIT;
    e->vx = e->vy = 0; e->grounded = 1; e->flat = e->far = e->sink = e->gap = 0; e->facing_left = 1;
    game_update(g, (MmInput){0});
    SYS_doVBlankProcess();
    if (g->health.energy != 89 || g->player.vx != -MM_HIT_KNOCK_VX) failed |= 64;
    x_hit = g->player.x;
    for (i = 0; i < MM_HIT_STUN_TICKS + 10; ++i) {
        game_update(g, (MmInput){.axis = -1});
        SYS_doVBlankProcess();
    }
    if (g->player.x >= x_hit || g->health.energy != 89) failed |= 64;
    /* Almost dead, the same enemy touches Samus and the game is over.
       Park the enemy while settling, or it walks into the teleport spot and the lethal hit
       happens early, inside the idle. */
    g->health.energy = 4; g->health.invulnerable = 0; g->health.stun = 0;
    e->active = 0;
    place(g, 256, 1176);
    idle(g, 40);
    if (!g->player.grounded) failed |= 16;
    e->active = 1; e->damage = 5; e->health = 15;
    e->x = (mm_pixel(g->player.x) + 5) * MM_UNIT; e->y = 1216 * MM_UNIT;
    e->vx = e->vy = 0; e->grounded = 1; e->flat = e->far = e->sink = e->gap = 0; e->facing_left = 0;
    game_update(g, (MmInput){0});
    SYS_doVBlankProcess();
    if (!g->over || !g->health.dead || g->health.energy) failed |= 128;
    if (after_death(g)) failed |= 256;
    idle(g, 40);
    if (!g->player.grounded) failed |= 16;
    return failed;
}

/* Etapa 7.2: every item of the room is on screen art and is taken by touch; it raises its counter,
   shows on the bar with its name below, and is still gone after leaving and coming back. */
static int spikes(Game *g)
{
    int i, frame, failed = 0;
    if (!game_change_room(g, ROOM_CRATERIA_2, room_crateria_2.player_initial_pos, -1)) return 1;
    for (i = 0; i < MM_ENEMY_MAX; ++i) g->enemies.enemies[i].active = 0;
    if (g->room->spike_count != 2) return 1;
    /* Beside the first claw nothing happens; a jump right under it does. */
    for (i = 0; i < 2; ++i) {
        const MmRect *spike = &g->room->spikes[0];
        mm_health_init(&g->health);
        place(g, (spike->left + spike->right) / 2 - 20 - (i ? 0 : 40), spike->bottom + 4 - g->player.hitbox.top);
        g->player.vy = -4 * MM_UNIT;
        for (frame = 0; frame < 8 && g->health.energy == 99; ++frame) { game_update(g, (MmInput){.jump_held = 1}); SYS_doVBlankProcess(); }
        if (g->health.energy != (i ? 99 - MM_SPIKE_DAMAGE : 99)) failed = 1;
        if (i && g->health.invulnerable != MM_SPIKE_INVULNERABLE_TICKS) failed = 1;
    }
    mm_health_init(&g->health);
    return failed;
}

static int item_pickups(Game *g)
{
    int failed = 0, i, wait;
    if (!game_change_room(g, ROOM_CRATERIA_2, room_crateria_2.player_initial_pos, -1)) return 1;
    mm_health_init(&g->health);
    g->health.energy = 40;
    g->weapon.missiles = g->weapon.missiles_max = 0;
    items_wait = TRUE;
    for (i = 0; i < g->room->item_count; ++i) {
        const MmItem *item = &g->room->items[i];
        Sprite *sprite = g->item_sprites[i];
        u16 abilities = g->progress.abilities;
        if (!sprite || sprite->definition != &items_sprite || sprite->animInd != item->kind) failed = 1;
        place(g, item->x - 12, item->y - 32);
        game_update(g, (MmInput){0});
        SYS_doVBlankProcess();
        if (g->item_sprites[i] || !mm_item_collected(&g->progress, item->flag) ||
            !(g->sounds & MM_SOUND_ITEM) || !g->item_message || g->door_prompt != g->item_message ||
            VDP_getReg(18) != MM_HUD_MESSAGE_ROW + 1) failed = 1;
        if (item->kind >= MM_ITEM_MORPH_BALL && g->progress.abilities != (abilities | 1 << item->kind)) failed = 1;
        /* The game stands still, message included, until the fanfare ends. The first item waits it all. */
        if (g->item_pause != MM_ITEM_PAUSE_TICKS) failed = 1;
        {
            u32 clock = g->frame;
            for (wait = 0; wait <= MM_ITEM_PAUSE_TICKS && g->item_pause; ++wait) {
                game_update(g, (MmInput){.axis = 1});
                if (i) g->item_pause = 0; else SYS_doVBlankProcess();
            }
            if (g->frame != clock || (!i && (wait > MM_ITEM_PAUSE_TICKS || wait < 300 || g->music_looping))) failed = 1;
        }
        game_update(g, (MmInput){0});
        SYS_doVBlankProcess();
        if (g->sounds & MM_SOUND_ITEM) failed = 1;
    }
    items_wait = FALSE;
    if (g->health.energy != 199 || g->weapon.missiles != MM_TANK_MISSILES || !hud_on_screen(g) ||
        window_cell(MM_HUD_TANK_COLUMN, 2) != TILE_ATTR_FULL(PAL0, TRUE, FALSE, FALSE, g->hud_tile + MM_HUD_TANK_FULL) ||
        window_cell(MM_HUD_MISSILE_COLUMN, 1) != TILE_ATTR_FULL(PAL0, TRUE, FALSE, FALSE, g->hud_tile + MM_HUD_MISSILE_OFF))
        failed = 1;
    idle(g, 200);
    if (g->item_message || VDP_getReg(18) != MM_HUD_ROWS) failed = 1;
    if (!game_change_room(g, ROOM_CRATERIA_1, room_crateria_1.player_initial_pos, -1) ||
        !game_change_room(g, ROOM_CRATERIA_2, room_crateria_2.player_initial_pos, -1)) return 1;
    for (i = 0; i < MM_ROOM_MAX_ITEMS; ++i) if (g->item_sprites[i]) failed = 1;
    mm_progress_init(&g->progress);
    return failed;
}

/* Etapa 7.3: a bomb is laid by the ball only once Samus has them; it shows its fuse, then the blast,
   hurts an enemy beside it and throws the ball. The Varia halves the damage of a touch. */
static int upgrades(Game *g)
{
    MmEnemy *e;
    int frame, failed = 0, y, top, blast = 0;
    if (!game_change_room(g, ROOM_CRATERIA_1, (Vect2D_s16){256, 1176}, -1)) return 1; /* Off the hatch, that takes her in. */
    e = only_enemy(g, MM_ENEMY_RIPPER);
    g->progress.abilities |= 1 << MM_ITEM_MORPH_BALL;
    mm_progress_apply(&g->progress, &g->player, &g->weapon);
    idle(g, 40);
    game_update(g, (MmInput){.down_pressed = 1, .aim_y = 1}); SYS_doVBlankProcess();
    idle(g, 5);
    game_update(g, (MmInput){.down_pressed = 1, .aim_y = 1}); SYS_doVBlankProcess();
    idle(g, 10);
    if (!g->player.ball) return 1;
    game_update(g, (MmInput){.shoot_pressed = 1, .shoot_held = 1}); SYS_doVBlankProcess();
    if (g->bombs.laid) failed = 1;
    g->progress.abilities |= 1 << MM_ITEM_BOMBS;
    game_update(g, (MmInput){.shoot_pressed = 1, .shoot_held = 1}); SYS_doVBlankProcess();
    if (!g->bombs.laid || !(g->sounds & MM_SOUND_BOMB_LAID)) failed = 1;
    y = top = g->player.y;
    e->active = 1; e->health = 200; e->damage = 0; e->vx = e->vy = 0;
    for (frame = 0; frame < 160; ++frame) {
        int i, shown = 0;
        if (frame < MM_BOMB_FUSE_TICKS) {
            e->x = g->player.x + 24 * MM_UNIT; e->y = g->player.y + 40 * MM_UNIT;
        }
        game_update(g, (MmInput){0});
        for (i = 0; i < MM_BOMB_MAX; ++i) {
            const MmBomb *bomb = &g->bombs.bombs[i];
            const Sprite *s = g->bomb_sprites[i];
            if (!bomb->fuse && !bomb->blast) { if (s->visibility) failed = 1; continue; }
            ++shown;
            if (!s->visibility || (s->definition == &bomb_blast_sprite) != (bomb->blast != 0)) failed = 1;
            if (bomb->blast) blast |= 1 << s->frameInd;
        }
        if (shown > 1) failed = 1;
        if (g->player.y < top) top = g->player.y;
        SYS_doVBlankProcess();
    }
    if (blast != 31 || e->health != 200 - MM_BOMB_DAMAGE || y - top < 30 * MM_UNIT || g->player.y != y) failed = 1;
    e->active = 0;
    mm_health_init(&g->health);
    g->progress.abilities |= 1 << MM_ITEM_VARIA;
    e->active = 1; e->damage = 20;
    e->x = g->player.x + 16 * MM_UNIT; e->y = g->player.y + 36 * MM_UNIT;
    game_update(g, (MmInput){0}); SYS_doVBlankProcess();
    if (g->health.energy != 89) failed = 1;
    e->active = 0;
    mm_progress_init(&g->progress); mm_progress_apply(&g->progress, &g->player, &g->weapon); mm_health_init(&g->health);
    return failed;
}

static u16 pal2(int index) { u16 c; SYS_disableInts(); c = PAL_getColor(32 + index); SYS_enableInts(); return c; }

/* Etapa 3.6: the Varia recolors Samus at once and across rooms; a hit flashes and then blinks her. */
static int suit_palettes(Game *g)
{
    int failed = 0, i, flashes = 0, hidden = 0;
    const Vect2D_s16 spawn = {288, 112};
    if (!game_change_room(g, ROOM_CRATERIA_4, spawn, -1)) return 1;
    for (i = 0; i < g->enemies.count; ++i) g->enemies.enemies[i].active = 0;
    idle(g, 2);
    if (pal2(2) != (pal_samus_power_suit.data[2] & 0xEEE)) failed = 1;
    g->progress.abilities |= 1 << MM_ITEM_VARIA;
    idle(g, 2);
    if (pal2(2) != (pal_samus_varia_suit.data[2] & 0xEEE)) failed = 1;
    mm_health_hit(&g->health, &g->player, 5, 0);
    for (i = 0; i < 100; ++i) {
        idle(g, 1);
        flashes += pal2(1) != (pal_samus_varia_suit.data[1] & 0xEEE);
        hidden += g->sprite->visibility == 0;
    }
    if (flashes < 3 || flashes > 4 || hidden < 40 || hidden > 48) failed = 1;
    if (g->sprite->visibility == 0 || pal2(1) != (pal_samus_varia_suit.data[1] & 0xEEE)) failed = 1;
    if (!game_change_room(g, ROOM_CRATERIA_4, spawn, -1) || pal2(2) != (pal_samus_varia_suit.data[2] & 0xEEE)) failed = 1;
    mm_progress_init(&g->progress);
    mm_health_init(&g->health);
    return failed;
}

/* Etapa 4.4: palettes, glow, charged orb, ice block Samus can stand on, and a door opened by the wave. */
static int beam_upgrades(Game *g)
{
    int failed = 0, i, frame, glow = 0;
    MmEnemy *e;
    const Vect2D_s16 spawn = {288, 112};
    if (!game_change_room(g, ROOM_CRATERIA_4, spawn, -1)) return 1;
    for (i = 0; i < g->enemies.count; ++i) g->enemies.enemies[i].active = 0;
    g->progress.abilities |= 1 << MM_ITEM_CHARGE | 1 << MM_ITEM_ICE;
    mm_progress_apply(&g->progress, &g->player, &g->weapon);
    idle(g, 30);
    if (g->shot_colors != beam_ice_sprite.palette->data) failed = 1;
    for (frame = 0; frame < 90; ++frame) {
        game_update(g, (MmInput){.shoot_pressed = !frame, .shoot_held = 1}); SYS_doVBlankProcess();
        glow += g->charge_sprite->visibility != 0;
    }
    if (glow < 30 || g->weapon.charge != MM_CHARGE_TICKS || g->suit_colors == pal_samus_power_suit.data) failed |= 2;
    game_update(g, (MmInput){0}); SYS_doVBlankProcess();
    for (i = 0; i < MM_BEAM_COUNT; ++i)
        if (g->weapon.beams[i].active && g->weapon.beams[i].damage == 90 &&
            g->beam_sprites[i]->definition == &beam_ice_impact_sprite) break;
    if (i == MM_BEAM_COUNT) failed |= 4;
    idle(g, 90);
    if (g->charge_sprite->visibility || g->suit_colors != pal_samus_power_suit.data) failed |= 2;
    /* A frozen Ripper under her feet carries Samus, harmless and blue; thawed, it lets her fall. */
    e = only_enemy(g, MM_ENEMY_RIPPER);
    e->active = 1; e->hitbox = (MmRect){0, 0, 16, 8}; e->damage = 5; e->health = 200; e->vx = e->vy = 0;
    place(g, 288, 80);
    e->x = 300 * MM_UNIT; e->y = 132 * MM_UNIT; e->frozen = 90;
    idle(g, 20);
    if (!g->player.grounded || mm_pixel(g->player.y) + g->player.hitbox.bottom != 132 || g->health.energy != 99) failed |= 8;
    if (!g->enemy_sprites[0] || (g->enemy_sprites[0]->attribut >> 13 & 3) != PAL3) failed |= 16;
    e->damage = 0;
    idle(g, 90);
    if (e->frozen || mm_pixel(g->player.y) + g->player.hitbox.bottom <= 132) failed |= 8;
    e->active = 0;
    mm_progress_init(&g->progress);
    /* The wave opens a blue door like any shot, and other rooms keep the beam's colors. */
    g->progress.abilities |= 1 << MM_ITEM_WAVE;
    if (!game_change_room(g, ROOM_CRATERIA_1, (Vect2D_s16){64, 592}, -1) || g->shot_colors != pal_beam_wave.data) failed |= 32;
    for (i = 0; i < g->enemies.count; ++i) g->enemies.enemies[i].active = 0;
    for (i = 0; i < g->door_lock_count; ++i) if (g->room->doors[i].position.x < 32 && g->room->doors[i].position.y > 500 && g->room->doors[i].position.y < 660) break;
    if (i == g->door_lock_count) return failed | 64;
    idle(g, 20);
    game_update(g, (MmInput){.axis = -1}); SYS_doVBlankProcess(); idle(g, 12);
    for (frame = 0; frame < 60; ++frame) { game_update(g, (MmInput){.shoot_pressed = !frame, .shoot_held = !frame}); SYS_doVBlankProcess(); }
    if (g->door_locks[i].state == MM_DOOR_CLOSED) failed |= 64;
    mm_progress_init(&g->progress); mm_progress_apply(&g->progress, &g->player, &g->weapon);
    return failed;
}

/* Etapa 3.3: tired stance, thrown by a hit, space jump and screw attack, which kills on touch and cuts bomb blocks. */
static int spin_upgrades(Game *g)
{
    int failed = 0, i, frame, seen = 0;
    MmEnemy *e;
    const Vect2D_s16 spawn = {288, 112};
    if (!game_change_room(g, ROOM_CRATERIA_4, spawn, -1)) return 1;
    for (i = 0; i < g->enemies.count; ++i) g->enemies.enemies[i].active = 0;
    idle(g, 40);
    g->health.energy = MM_LOW_ENERGY; idle(g, 1);
    if ((g->animation & ~1) != PLAYER_ANIM_STAND_R) failed = 1;
    g->health.energy = MM_LOW_ENERGY - 1; idle(g, 90);
    if (!g->alarm) failed = 1;
    g->health.energy = MM_ALARM_ENERGY + 1; idle(g, 1);
    if (g->alarm) failed = 1;
    g->health.energy = MM_LOW_ENERGY - 1; idle(g, 1);
    if ((g->animation & ~1) != PLAYER_ANIM_LOW_HEALTH_R) failed = 1;
    game_update(g, (MmInput){.down_pressed = 1, .aim_y = 1}); SYS_doVBlankProcess(); idle(g, 20);
    if ((g->animation & ~1) != PLAYER_ANIM_CROUCH_LOW_HEALTH_R) failed = 1;
    mm_health_init(&g->health);
    place(g, 288, 112); idle(g, 30);
    mm_health_hit(&g->health, &g->player, 5, 1); idle(g, 2);
    if ((g->animation & ~1) != PLAYER_ANIM_KNOCKBACK_R) failed = 1;
    idle(g, 100);
    for (i = 0; i < 2; ++i) {
        u16 row = i ? PLAYER_ANIM_SCREW_ATTACK_R : PLAYER_ANIM_SPACE_JUMP_R;
        g->progress.abilities |= 1 << (i ? MM_ITEM_SCREW_ATTACK : MM_ITEM_SPACE_JUMP);
        if (!game_change_room(g, ROOM_CRATERIA_4, spawn, -1)) return 1;
        e = only_enemy(g, MM_ENEMY_SKREE);
        mm_health_init(&g->health);
        idle(g, 30);
        for (frame = 0; frame < 6; ++frame) { game_update(g, (MmInput){.axis = 1}); SYS_doVBlankProcess(); }
        for (frame = 0; frame < 24; ++frame) {
            if (frame == 12) {
                e->active = 1; e->frozen = 0; e->health = 200; e->damage = 5; e->hitbox = (MmRect){0, 0, 16, 16};
                e->x = g->player.x + 12 * MM_UNIT; e->y = g->player.y + 24 * MM_UNIT;
            }
            game_update(g, (MmInput){.axis = 1, .jump_pressed = !frame, .jump_held = 1}); SYS_doVBlankProcess();
            if ((g->animation & ~1) == row) seen |= 1 << i;
            if (g->suit_colors == pal_samus_power_green_1.data) seen |= 4 << i;
        }
        if (i ? e->active || g->health.energy != 99 : !e->active || g->health.energy != 94) failed = 1;
        e->active = 0;
    }
    if (seen != (1 | 2 | 8)) failed = 1;
    /* West, through the bomb blocks. */
    if (!game_change_room(g, ROOM_CRATERIA_4, spawn, -1)) return 1;
    for (i = 0; i < g->enemies.count; ++i) g->enemies.enemies[i].active = 0;
    idle(g, 30);
    for (frame = 0; frame < 60; ++frame) {
        game_update(g, (MmInput){.axis = -1, .jump_pressed = frame == 3, .jump_held = frame < 12}); SYS_doVBlankProcess();
    }
    for (i = seen = 0; i < 6; ++i) seen += g->broken_blocks[i];
    if (!seen) failed = 1;
    mm_progress_init(&g->progress); mm_progress_apply(&g->progress, &g->player, &g->weapon);
    mm_health_init(&g->health);
    return failed;
}

/* Etapa 7.1: the cell follows Samus from room to room and what she explored stays on the map. */
static int map_follows(Game *g)
{
    int failed = 0, i, blinks = 0;
    if (!game_change_room(g, ROOM_CRATERIA_1, (Vect2D_s16){24, 624}, -1)) return 1;
    idle(g, 4);
    if (!hud_on_screen(g) || g->map_column != 23 || g->map_row != 2) failed = 1;
    if (!game_change_room(g, ROOM_CRATERIA_3, (Vect2D_s16){1216, 112}, -1)) return 1;
    for (i = 0; i < 32; ++i) {
        idle(g, 1);
        blinks += g->hud_cells[MM_HUD_MAP_ROW + 1][MM_HUD_MAP_COLUMN + 2] == MM_HUD_MAP_HERE;
    }
    if (!hud_on_screen(g) || g->map_column != 22 || g->map_row != 2 || blinks != 16) failed = 1;
    if (g->hud_cells[MM_HUD_MAP_ROW + 1][MM_HUD_MAP_COLUMN + 3] != MM_HUD_MAP_ROOM + world_map_walls[MM_MAP_CRATERIA][2][23]) failed = 1;
    return failed;
}

/* To the other screen: B glows first, and nothing else counts until then. */
static bool turn_pause(Pause *pause, Game *g)
{
    u16 frames = 0, screen = pause->screen;
    pause_step(pause, g, 0, BUTTON_B);
    if (!pause->lit) return FALSE;
    while (pause->turning && ++frames < 60) {
        if (pause->screen != screen) return FALSE;
        SYS_doVBlankProcess();
        pause_step(pause, g, 0, BUTTON_A | BUTTON_DOWN);
    }
    return frames == 5 && pause->screen != screen && !pause->lit;
}

/* The map and the equipment: the room waits behind them and comes back with every tile and color, but for what
   was turned off. */
static int pausing(Game *g)
{
    static Pause pause;
    static u16 before[64];
    MmProgress kept = g->progress;
    MmBody player;
    int failed = 0, i;
    VDPSprite first;
    u32 frame;
    if (!game_change_room(g, ROOM_CRATERIA_1, room_crateria_1.player_initial_pos, -1)) return 1;
    idle(g, 20);
    g->progress.abilities = 1 << MM_ITEM_MORPH_BALL | 1 << MM_ITEM_VARIA | 1 << MM_ITEM_WAVE;
    g->progress.unequipped = 0;
    idle(g, 2);
    if (smoke_color(32 + 6) != pal_samus_varia_suit.data[6]) failed = 1;
    PAL_getColors(0, before, 64);
    player = g->player; frame = g->frame;
    first = vdpSpriteCache[0];
    pause_open(&pause, g);
    SYS_doVBlankProcess();
    /* The bracket over and to the left of her cell, all the way out in the first frame. */
    if (vram_word(VDP_SPRITE_TABLE + 6) != 0x80 + (1 + g->map_column - pause.left) * 8 - 6 ||
        vram_word(VDP_SPRITE_TABLE) != 0x80 + (6 + g->map_row - pause.top) * 8 - 6) failed = 1;
    if (pause_step(&pause, g, 0, 0) || !vram_holds(&pause_tiles, TILE_USER_INDEX) || (VDP_getReg(18) & 0x1F) != 28) failed = 1;
    /* Beam first: right goes to the closest row, the bombs' neighbour she has, and up to the suit. */
    if (!turn_pause(&pause, g) || pause.screen != PAUSE_EQUIPMENT || pause.item != 2) failed = 1;
    if (pause_step(&pause, g, 0, BUTTON_A) || mm_has(&g->progress, MM_ITEM_WAVE)) failed = 1;
    pause_step(&pause, g, 0, BUTTON_RIGHT);
    if (pause.item != 4) failed = 1;
    pause_step(&pause, g, 0, BUTTON_DOWN); /* Nothing below. */
    if (pause.item != 4) failed = 1;
    pause_step(&pause, g, 0, BUTTON_UP);
    if (pause.item != 3 || pause_step(&pause, g, 0, BUTTON_A) || mm_has(&g->progress, MM_ITEM_VARIA)) failed = 1;
    if (pause.lit != PAUSE_KEY_RIGHT || !turn_pause(&pause, g) || pause.screen != PAUSE_MAP || !pause_step(&pause, g, 0, BUTTON_START)) failed = 1;
    pause_close(&pause, g);
    if (vram_word(VDP_SPRITE_TABLE + 6) != first.x || vram_word(VDP_SPRITE_TABLE + 4) != first.attribut) failed = 1; /* The room's are back. */
    for (i = 0; i < 64; ++i)
        if (smoke_color(i) != (i < 32 || i >= 48 ? before[i] : pal_samus_power_suit.data[i - 32]) && i % 16) failed = 1;
    if (!vram_holds(g->room->tileset_fg, TILE_USER_INDEX) || g->frame != frame || g->player.x != player.x || g->player.y != player.y ||
        (g->weapon.upgrades & MM_BEAM_WAVE)) failed = 1;
    idle(g, 2);
    if (!hud_tiles_intact(g)) failed = 1;
    /* A room whose foreground has fewer tiles than the pause: the ones of the background come back too. */
    if (!game_change_room(g, ROOM_CRATERIA_2, room_crateria_2.player_initial_pos, -1)) return 1;
    idle(g, 2);
    pause_open(&pause, g);
    pause_close(&pause, g);
    if (g->room->tileset_fg->numTile >= PAUSE_TILES || !room_loaded(g)) failed = 1;
    g->progress = kept;
    mm_progress_apply(&g->progress, &g->player, &g->weapon);
    idle(g, 2);
    return failed;
}

/* Etapa 7.4: down at the ship refills and saves; the other copy answers when the newest is damaged. */
static int saving(Game *g)
{
    MmProgress before = g->progress;
    int failed = 0;
    u16 i;
    for (i = 0; i < MM_SAVE_COPIES; ++i) put_save_byte(i * SAVE_COPY_SPACING, 0);
    if (savefile_read(&test_save)) failed = 1;
    if (!game_change_room(g, ROOM_CRATERIA_1, (Vect2D_s16){900, 1184}, -1)) return 1;
    idle(g, 20);
    game_update(g, (MmInput){.aim_y = 1, .down_pressed = 1}); /* Away from the ship it only crouches. */
    if (savefile_read(&test_save) || !g->player.crouching) failed = 1;
    if (!game_change_room(g, ROOM_CRATERIA_1, (Vect2D_s16){1133, 1064}, -1)) return 1;
    idle(g, 20);
    if (!g->player.grounded || g->door_prompt || mm_pixel(g->player.y) != 1064) failed = 1;
    g->health.energy_max = 199; g->health.energy = 12;
    g->weapon.missiles_max = 10; g->weapon.missiles = 3;
    g->progress.abilities |= MM_CRATERIA_MAP;
    game_update(g, (MmInput){.aim_y = 1, .down_pressed = 1});
    for (i = 0; i < 900 && g->ship.state != MM_SHIP_IDLE && !(g->sounds & MM_SOUND_SAVE); ++i) idle(g, 1);
    if (g->health.energy != 199 || g->weapon.missiles != 10 || g->item_message || !(g->sounds & MM_SOUND_SAVE)) failed = 1;
    for (; i < 900 && g->ship.state != MM_SHIP_IDLE; ++i) idle(g, 1);
    if (!savefile_read(&test_save) || test_save.energy_max != 199 || test_save.missiles_max != 10 || test_save.station != MM_STATION_SHIP ||
        test_save.progress.collected != before.collected || test_save.progress.abilities != (before.abilities | MM_CRATERIA_MAP)) failed = 1;
    g->progress = before;
    g->map_column = -1;
    for (i = 0; i < MM_MAP_BYTES; ++i) if (test_save.explored[MM_MAP_CRATERIA][i] != g->explored[MM_MAP_CRATERIA][i]) failed = 1;
    g->player.crouching = 0;
    test_save.energy_max = 299;
    if (!savefile_write(&test_save) || !savefile_read(&test_save) || test_save.energy_max != 299) failed = 1;
    put_save_byte(SAVE_COPY_SPACING + 30, 0x5A); /* An explored row far from Crateria's rooms. */
    if (!savefile_read(&test_save) || test_save.energy_max != 199) failed = 1;
    mm_health_init(&g->health);
    idle(g, 20);
    return failed;
}

static u16 plane_a_tile(u16 x, u16 y);
static bool door_colors(u16 entry, const u16 *want)
{
    return (PAL_getColor(entry) & 0xEEE) == want[0] && (PAL_getColor(entry + 1) & 0xEEE) == want[1] && (PAL_getColor(entry + 2) & 0xEEE) == want[2];
}

/* The red doors: five missiles, and blue from then on, in the save too. Then the ship, in and out, and the start of a new game. */
static u16 doors_and_ship(Game *g)
{
    static const u16 red[3] = {0x20A, 0x82C, 0xEAE};
    static MmProgress before; before = g->progress;
    const u16 *blue;
    u16 failed = 0, i, shots, missed = 0, was, saves = 0;
    g->progress.doors = 0;
    if (!game_change_room(g, ROOM_CRATERIA_14, (Vect2D_s16){700, 112}, -1)) return 1;
    for (i = 0; i < g->enemies.count; ++i) g->enemies.enemies[i].active = 0;
    blue = &g->room->palette_bg->data[9];
    if (!door_colors(25, red)) failed |= 2;
    idle(g, 20);
    g->player.facing_left = FALSE;
    video_dump(g, 72);
    game_update(g, (MmInput){.shoot_pressed = 1}); /* The beam does nothing to it. */
    idle(g, 30);
    if (g->door_locks[1].hits || g->door_locks[1].flash) failed |= 4;
    g->weapon.missiles = g->weapon.missiles_max = 10;
    g->weapon.selected = MM_WEAPON_MISSILE;
    for (i = shots = 0; i < 300 && g->door_locks[1].state == MM_DOOR_CLOSED; ++i) {
        game_update(g, (MmInput){.shoot_pressed = i % 40 == 0});
        SYS_doVBlankProcess();
        if (g->door_locks[1].flash == 20) { SYS_doVBlankProcess(); shots += door_colors(25, blue); }
    }
    if (g->weapon.missiles != 5 || shots != 4 || g->progress.doors != 1) failed |= 8;
    place(g, 40, 112); /* The blue door of the other end keeps its color. */
    for (i = 0; i < 90; ++i) { game_update(g, (MmInput){0}); SYS_doVBlankProcess(); }
    if (g->camera.x < 100 && !door_colors(25, blue)) failed |= 16;
    if (!game_change_room(g, ROOM_CRATERIA_14, (Vect2D_s16){700, 112}, -1)) return 1;
    for (i = 0; i < g->enemies.count; ++i) g->enemies.enemies[i].active = 0;
    idle(g, 20);
    g->player.facing_left = FALSE;
    g->weapon.selected = MM_WEAPON_BEAM;
    if (g->locked || !door_colors(25, blue) || shoot_door(g, 1) < 0) failed |= 32;
    if (!game_change_room(g, ROOM_BRINSTAR_2, (Vect2D_s16){108, 78}, -1)) return 1;
    idle(g, 20);
    if (!door_colors(22, red) || !door_colors(25, &g->room->palette_bg->data[9])) failed |= 64;
    video_dump(g, 73);
    g->progress = before;
    /* In the ship: no control, all refilled, saved, and back where she was. */
    if (!game_change_room(g, ROOM_CRATERIA_1, (Vect2D_s16){1133, 1064}, -1)) return 1;
    idle(g, 30);
    g->health.energy = 60; g->weapon.missiles = 0;
    game_update(g, (MmInput){.aim_y = 1, .down_pressed = 1});
    SYS_doVBlankProcess();
    for (i = 0; i < 900 && g->ship.state != MM_SHIP_IDLE; ++i) {
        u32 start;
        if (g->ship.state == MM_SHIP_LOWERING && g->ship.sink == 24) video_dump(g, 74);
        was = g->ship.state;
        start = vtimer;
        game_update(g, (MmInput){.axis = 1});
        if (vtimer != start) { /* Writing the battery memory takes more than a frame; the picture stands still then. */
            if ((g->sounds & MM_SOUND_SAVE) || (was != g->ship.state && g->ship.state == MM_SHIP_IDLE)) ++saves;
            else { ++missed; mm_smoke_ship[3] = was << 8 | g->ship.ticks; }
        }
        SYS_doVBlankProcess();
        if (g->ship.state == MM_SHIP_INSIDE && g->sprite->visibility) failed |= 128;
    }
    mm_smoke_ship[0] = i;
    if (i < 600 || i > 700 || g->health.energy != g->health.energy_max || g->weapon.missiles != g->weapon.missiles_max || g->hatch_sprite ||
        !savefile_read(&test_save) || test_save.station != MM_STATION_SHIP || mm_pixel(g->player.x) != 1133 || mm_pixel(g->player.y) != 1064) failed |= 256;
    if (plane_a_tile(1152 / 8, 1120 / 8) & TILE_ATTR_PRIORITY_MASK) failed |= 512;
    idle(g, 3);
    game_update(g, (MmInput){.axis = 1});
    if (!g->player.vx) failed |= 1024;
    /* A new game starts inside. */
    game_close(g);
    if (!game_new(g)) return failed | 2048;
    if (g->sprite->visibility) failed |= 128;
    for (i = 0; i < 500 && g->ship.state != MM_SHIP_IDLE; ++i) {
        u32 start;
        if (g->ship.state == MM_SHIP_RAISING && g->ship.sink == 20) video_dump(g, 75);
        was = g->ship.state;
        start = vtimer;
        game_update(g, (MmInput){.axis = 1});
        if (vtimer != start) { /* Writing the battery memory takes more than a frame; the picture stands still then. */
            if ((g->sounds & MM_SOUND_SAVE) || (was != g->ship.state && g->ship.state == MM_SHIP_IDLE)) ++saves;
            else { ++missed; mm_smoke_ship[3] = was << 8 | g->ship.ticks; }
        }
        SYS_doVBlankProcess();
    }
    mm_smoke_ship[1] = i;
    mm_smoke_ship[2] = missed;
    mm_smoke_ship[4] = saves;
    if (i != 336 || missed || !savefile_read(&test_save) || test_save.missiles_max || g->item_message) failed |= 4096;
    return failed;
}

/* The menus outside the game: the three games, with their copies and erasures, and the pictures of every screen. */
static void file_press(FileScreen *s, u16 button)
{
    file_step(s, button);
    SYS_doVBlankProcess();
}

static u16 plane_a_tile(u16 x, u16 y);

/* The opening, whole: how long it takes, whether a picture loses frames as it moves, and a view of each part. */
static u16 opening_fails(Game *g)
{
    static const u16 views[] = {206, 406, 491, 819, 1269, 1448}, moves[][2] = {{107, 319}, {422, 568}, {670, 886}, {1070, 1453}};
    u16 frame = 0, view = 0, i;
    u32 before;
    bool over = FALSE, read = FALSE; /* read: the video memory was just read, with the interrupts off. */
    mm_smoke_opening[1] = 0;
    title_open(TRUE);
    SYS_doVBlankProcess();
    while (!over && frame < 2000) {
        before = vtimer;
        over = title_step();
        SYS_doVBlankProcess();
        for (i = 0; i < sizeof(moves) / sizeof(moves[0]); ++i)
            if (!read && frame >= moves[i][0] && frame <= moves[i][1]) mm_smoke_opening[1] += vtimer - before - 1;
        read = view < sizeof(views) / sizeof(views[0]) && frame == views[view];
        if (read) video_dump(g, 56 + view++);
        ++frame;
    }
    mm_smoke_opening[0] = frame;
    return (over ? 0 : 16384) | (mm_smoke_opening[1] ? 8192 : 0) | (XGM2_isPlayingPCM(SOUND_PCM_CH1_MSK) ? 0 : 16384);
}

static u16 menus(Game *g)
{
    static FileScreen s;
    static SoundTest test;
    static Pause pause;
    Menu menu;
    u16 failed = 0, i;
    for (i = 0; i < SAVE_SLOTS * SAVE_SLOT_SPACING; i += SAVE_COPY_SPACING) put_save_byte(i, 0);
    game_end(g);
    failed |= opening_fails(g);
    for (i = 0; i < 4; ++i) { title_step(); SYS_doVBlankProcess(); }
    video_dump(g, 62);
    if (!plane_a_tile(10, 23) || !plane_a_tile(10, 24)) failed |= 2048;
    for (i = 0; i < 32; ++i) { title_step(); SYS_doVBlankProcess(); }
    if (plane_a_tile(10, 23) || plane_a_tile(10, 24) || !plane_a_tile(12, 26)) failed |= 2048;
    screen_close(TRUE);
    /* A button in the middle of it: straight to the title, which starts to blink at once. */
    title_open(TRUE);
    for (i = 0; i < 200; ++i) { title_step(); SYS_doVBlankProcess(); }
    title_skip();
    SYS_doVBlankProcess();
    if (!title_step() || smoke_color(4) != title_colors[4] || !plane_a_tile(10, 23) || !XGM2_isPlayingPCM(SOUND_PCM_CH1_MSK)) failed |= 16384;
    screen_close(TRUE);
    /* Nothing saved: no copies to make, and a place is a new game. */
    savefile_select(0);
    file_open(&s, &test_save);
    PAL_waitFadeCompletion();
    file_press(&s, 0);
    video_dump(g, 63);
    for (i = 0; i < SAVE_SLOTS; ++i)
        if (plane_a_tile(26, 5 + i * 5) || !plane_a_tile(15, 5 + i * 5)) failed |= 4096;
    file_press(&s, BUTTON_UP);
    if (s.selected != 6) failed |= 1;
    file_press(&s, BUTTON_UP); file_press(&s, BUTTON_UP);
    if (s.selected != 2) failed |= 1; /* Over the rows that are not there. */
    file_press(&s, BUTTON_A);
    for (i = 1; file_step(&s, 0) != FILE_PLAY && i < 100; ++i) SYS_doVBlankProcess();
    if (i != 60 || savefile_selected() != 2) failed |= 2;
    screen_close(TRUE);
    /* The one the older ROMs wrote is the first, and each keeps its own. */
    memset(&test_save, 0, sizeof test_save);
    test_save.energy = 250; test_save.energy_max = 399; test_save.seconds = 3 * 3600UL + 25 * 60;
    savefile_select(0);
    if (!savefile_write(&test_save)) failed |= 4;
    test_save.energy = 1499; test_save.energy_max = 1499; test_save.seconds = 400000UL;
    savefile_select(1);
    if (!savefile_write(&test_save)) failed |= 4;
    savefile_select(0);
    file_open(&s, &test_save);
    PAL_waitFadeCompletion();
    file_press(&s, 0);
    video_dump(g, 64);
    if (!plane_a_tile(26, 5) || !plane_a_tile(26, 10) || plane_a_tile(26, 15)) failed |= 4096;
    if (!s.games[0].used || !s.games[1].used || s.games[2].used || s.games[0].tanks != 3 || s.games[0].full_tanks != 2 ||
        s.games[0].energy != 50 || s.games[1].tanks != 14) failed |= 8;
    /* Cancel and confirm together must never overwrite or erase a game. */
    s.selected = 3;
    file_press(&s, BUTTON_A); file_press(&s, BUTTON_A);
    if (plane_a_tile(15, 15) != TILE_USER_INDEX + MENU_BACKDROP_TILES + MENU_SPRITE_TILES + MENU_BIG + ('L' - MENU_FIRST) * 2)
        failed |= 4096;
    file_press(&s, BUTTON_A);
    file_press(&s, BUTTON_DOWN);
    file_press(&s, BUTTON_B | BUTTON_START);
    savefile_select(1);
    if (s.mode != FILE_PICK || s.selected != 3 || !savefile_read(&test_save) || test_save.energy != 1499) failed |= 32;
    savefile_select(0);
    s.selected = 4;
    file_press(&s, BUTTON_A); file_press(&s, BUTTON_A); file_press(&s, BUTTON_UP);
    file_press(&s, BUTTON_B | BUTTON_C);
    if (s.mode != FILE_PICK || s.selected != 4 || !savefile_read(&test_save) || test_save.energy != 250) failed |= 64;
    /* The first, over the second: the question starts at "no", and no does nothing. */
    for (i = 0; i < 2; ++i) {
        s.selected = 3;
        file_press(&s, BUTTON_A); file_press(&s, BUTTON_A);
        if (s.mode != FILE_COPY_TO || s.selected != 1) failed |= 16; /* Not onto itself. */
        file_press(&s, BUTTON_A);
        if (s.mode != FILE_COPY_SURE || s.selected != 5) failed |= 16;
        if (!i) video_dump(g, 65);
        if (i) file_press(&s, BUTTON_DOWN);
        file_press(&s, BUTTON_A);
        if (s.mode != FILE_PICK || s.failed || s.games[1].tanks != (i ? 3 : 14)) failed |= 32;
    }
    /* Erases the first: the copy stays. */
    s.selected = 4;
    file_press(&s, BUTTON_A); file_press(&s, BUTTON_A); file_press(&s, BUTTON_UP); file_press(&s, BUTTON_A);
    if (s.games[0].used || !s.games[1].used || s.failed || s.mode != FILE_PICK || savefile_selected()) failed |= 64;
    if (savefile_read(&test_save)) failed |= 64;
    savefile_select(1);
    if (!savefile_read(&test_save) || test_save.energy != 250 || test_save.seconds != 12300) failed |= 128;
    savefile_erase();
    savefile_select(0);
    if (file_step(&s, BUTTON_B) != FILE_BACK) failed |= 256;
    screen_close(FALSE);
    sound_test_open(&test);
    PAL_waitFadeCompletion();
    for (i = 0; i < 6; ++i) sound_test_step(&test, BUTTON_RIGHT);
    sound_test_step(&test, BUTTON_DOWN);
    for (i = 0; i < 4; ++i) sound_test_step(&test, BUTTON_LEFT);
    SYS_doVBlankProcess();
    video_dump(g, 66);
    screen_close(FALSE);
    game_over_open(&menu, TRUE);
    PAL_waitFadeCompletion();
    menu_step(&menu, 0);
    SYS_doVBlankProcess();
    video_dump(g, 67);
    screen_close(FALSE);
    if (!game_init(g, ROOM_CRATERIA_1)) return failed | 512;
    idle(g, 30);
    g->progress.abilities = 0x0FFF & ~(1 << MM_ITEM_WAVE);
    g->progress.unequipped = 1 << MM_ITEM_BOMBS;
    for (i = 0; i < 12; ++i) mm_map_explore(g->explored[MM_MAP_CRATERIA], g->map_column + i % 6 - 3, g->map_row - i / 6);
    g->progress.abilities |= MM_CRATERIA_MAP;
    pause_open(&pause, g);
    /* The arrows at their brightest, one for each side there is more to see, and B lit. */
    while (pause.ticks != 32) { SYS_doVBlankProcess(); pause_step(&pause, g, 0, 0); }
    SYS_doVBlankProcess();
    if (smoke_color(PAL2 * 16 + PAUSE_ARROW_COLOR) != 0x0AC) failed |= 1024;
    pause_step(&pause, g, 0, BUTTON_B);
    SYS_doVBlankProcess();
    if (smoke_color(PAL2 * 16 + PAUSE_ARROW_COLOR) != 0x0EE || smoke_color(PAL2 * 16 + PAUSE_GLOW_COLOR) != 0x2EE) failed |= 1024;
    if ((vdpSpriteCache[8].x != 0x80 - 32) != (pause.left + 30 <= pause.last_column) || vdpSpriteCache[8].x == 0x80 - 32 ||
        vdpSpriteCache[14].x != 0x80 + 220) failed |= 1024;
    video_dump(g, 68);
    while (pause.turning) { SYS_doVBlankProcess(); pause_step(&pause, g, 0, 0); }
    SYS_doVBlankProcess();
    pause_step(&pause, g, 0, BUTTON_A);
    SYS_doVBlankProcess();
    if (vdpSpriteCache[8].x != 0x80 - 32) failed |= 1024;
    video_dump(g, 69);
    pause_close(&pause, g);
    mm_progress_init(&g->progress);
    return failed;
}

static u16 plane_a_tile(u16 x, u16 y)
{
    u16 value;
    SYS_disableInts();
    *(vu32 *)VDP_CTRL_PORT = VDP_READ_VRAM_ADDR((u32)(VDP_getBGAAddress() +
        ((y & (VDP_getPlaneHeight() - 1)) * VDP_getPlaneWidth() + (x & (VDP_getPlaneWidth() - 1))) * 2));
    value = *(vu16 *)VDP_DATA_PORT;
    SYS_enableInts();
    return value & 0x7FF;
}

/* Etapa 6.6: the bomb blocks of Crateria 4 stop Samus and shots, a blast opens them on the plane and in
   the collision, they stay open after scrolling away and back, and the room brings them back. */
static int bomb_blocks(Game *g)
{
    int failed = 0, i, frame;
    const Vect2D_s16 spawn = {288, 112};
    if (!game_change_room(g, ROOM_CRATERIA_4, spawn, -1)) return 1;
    for (i = 0; i < g->enemies.count; ++i) g->enemies.enemies[i].active = 0;
    g->progress.abilities |= 1 << MM_ITEM_BOMBS | 1 << MM_ITEM_MORPH_BALL;
    mm_progress_apply(&g->progress, &g->player, &g->weapon);
    for (frame = 0; frame < 60; ++frame) { game_update(g, (MmInput){.axis = -1}); SYS_doVBlankProcess(); }
    if (mm_pixel(g->player.x) + g->player.hitbox.left != 272) failed = 1;
    for (frame = 0; frame < 40; ++frame) {
        game_update(g, (MmInput){.shoot_pressed = !(frame & 15), .shoot_held = 1}); SYS_doVBlankProcess();
    }
    for (i = 0; i < 6; ++i) if (g->broken_blocks[i]) failed = 1;
    if (!plane_a_tile(33, 19) || !plane_a_tile(32, 18)) failed = 1;
    idle(g, 30);
    for (i = 0; i < 2; ++i) {
        game_update(g, (MmInput){.down_pressed = 1, .aim_y = 1}); SYS_doVBlankProcess();
        idle(g, 5);
    }
    if (!g->player.ball) failed = 1;
    /* Two bombs: the second one goes off under the ball thrown into the first gap. */
    for (i = 0; i < 2; ++i) {
        game_update(g, (MmInput){.shoot_pressed = 1, .shoot_held = 1}); SYS_doVBlankProcess();
        for (frame = 0; frame < 130; ++frame) {
            game_update(g, (MmInput){.axis = frame > 100 ? -1 : 0}); SYS_doVBlankProcess();
        }
        if (!i && (!g->broken_blocks[5] || plane_a_tile(33, 19) || plane_a_tile(32, 18))) failed = 1;
    }
    if (!g->broken_blocks[4] || plane_a_tile(31, 19)) failed = 1;
    /* Far away and back: the map redraws those columns through its callback. */
    place(g, 1100, 112); idle(g, 4);
    place(g, 288, 112); idle(g, 4);
    if (plane_a_tile(33, 19) || plane_a_tile(31, 19)) failed = 1;
    if (!game_change_room(g, ROOM_CRATERIA_4, spawn, -1) || g->broken_blocks[5] || !plane_a_tile(33, 19)) failed = 1;
    /* The door in the floor shows its own art, open or shut. */
    for (i = 0; i < g->door_lock_count; ++i)
        if (g->room->doors[i].facing == ROOM_DOOR_FACING_UP && g->door_sprites[i]->definition != &door_cap_vertical) failed = 1;
    /* A ball rolls through a door as a ball (B7), but a restart without a door stands Samus up. */
    g->player.ball = 1;
    if (!game_change_room(g, ROOM_CRATERIA_4, spawn, 0) || !g->player.ball ||
        g->player.hitbox.top != mm_samus_boxes[MM_BOX_BALL].top) failed = 1;
    idle(g, 10);
    if (!g->player.ball) failed = 1;
    if (!game_change_room(g, ROOM_CRATERIA_4, spawn, -1) || g->player.ball) failed = 1;
    mm_progress_init(&g->progress);
    return failed;
}

/* Etapas 3.5 and 5.5: hardware sprites of the frame just drawn, from the engine's own table. */
static void count_sprites(void)
{
    static u8 lines[224];
    u16 i = 0, total = 0, line, y;
    memset(lines, 0, sizeof lines);
    do {
        const VDPSprite *s = &vdpSpriteCache[i];
        u16 height = ((s->size & 3) + 1) * 8, top = s->y & 0x3FF;
        if (s->y) {
            ++total;
            for (y = 0; y < height; ++y) {
                line = top + y - 0x80;
                if (line < 224 && ++lines[line] > mm_smoke_sprites[1]) mm_smoke_sprites[1] = lines[line];
            }
        }
        i = s->link;
    } while (i && total < 80);
    if (total > mm_smoke_sprites[0]) mm_smoke_sprites[0] = total;
    if (SPR_getFreeVRAM() < mm_smoke_sprites[2]) mm_smoke_sprites[2] = SPR_getFreeVRAM();
}

/* Every room, walking and shooting from its entrance: the H32 picture holds 64 sprites, 16 a line. */
static int sprite_budget(Game *g)
{
    static u8 unseen[MM_ENEMY_MAX]; /* Sprites come one a frame. */
    int room, frame, i, failed = 0;
    mm_smoke_sprites[2] = 0xFFFF;
    for (room = 0; room < ROOM_COUNT; ++room) {
        if (!game_change_room(g, room, room_get(room)->player_initial_pos, -1)) return 1;
        for (frame = 0; frame < 120; ++frame) {
            game_update(g, (MmInput){.axis = frame < 60 ? -1 : 1, .shoot_held = 1, .shoot_pressed = frame % 10 == 0});
            count_sprites();
            for (i = 0; i < g->enemies.count; ++i) {
                unseen[i] = frame && enemy_in_view(g, i) && !g->enemy_sprites[i] ? unseen[i] + 1 : 0;
                if (unseen[i] > 4) failed = 1;
            }
            SYS_doVBlankProcess();
        }
    }
    if (sky_follows(g) || rain_falls(g) || cave_enemies(g) || alcoon_attack(g) || maw_attack(g)) failed = 1;
    if (mm_smoke_sprites[0] > 64 || mm_smoke_sprites[1] > 16) failed = 1;
    return failed;
}

/* The Bomb Torizo: the statue, the bombs, the locked door, the fight in its three stages and the way out. */
volatile u16 mm_smoke_torizo[10]; /* What failed, frames of the fight, lines left in the worst, frames running out and missed,
    sprites in a frame and in a line, attacks seen, bytes of DMA in the worst and samples with a line too full. */
#define TORIZO_CROWDED 8 /* Out of 300: Samus, a wave and its two arms at the same height. The far limb loses those lines. */
#define TORIZO_FRAMES 2400
static u16 torizo_fight(Game *g)
{
    volatile u16 *out = mm_smoke_torizo;
    MmTorizo *t = &g->torizo;
    u16 failed = 0, i, frame, seen = 0, captured = 0, crowded = 0;
    /* The way in stays open while the statue has the bombs, and she can go back. */
    if (!game_change_room(g, ROOM_CRATERIA_15, (Vect2D_s16){24, 112}, 1) || !room_loaded(g)) return 1;
    if (t->state != MM_TORIZO_STATUE || !g->item_sprites[0]) failed |= 1;
    mm_lock_init(&g->door_locks[0], 1);
    g->arrival_door = 0;
    place(g, 100, 160);
    idle(g, 60);
    if (g->door_locks[0].state != MM_DOOR_OPEN || !mm_rect_blocked(&g->world, (MmRect){210, 162, 212, 164})) failed |= 2;
    if (!plays(g, MUSIC_CAVE)) failed |= 8192;
    video_dump(g, 44);
    place(g, 176, 100); /* She comes down on the hand. */
    for (i = 0; i < 60 && t->state == MM_TORIZO_STATUE; ++i) idle(g, 1);
    if (!mm_has(&g->progress, MM_ITEM_BOMBS) || t->state != MM_TORIZO_CRUMBLING) return failed | 4;
    place(g, 100, 160);
    idle(g, 80);
    if (g->door_locks[0].state != MM_DOOR_CLOSED || !g->sealed) failed |= 8;
    /* No shot opens it. */
    place(g, 60, 112);
    g->player.facing_left = 1;
    game_update(g, (MmInput){.shoot_pressed = 1, .shoot_held = 1});
    SYS_doVBlankProcess();
    idle(g, 10);
    if (g->door_locks[0].state != MM_DOOR_CLOSED || PAL_getColor(16 + 9) == g->room->palette_bg->data[9]) failed |= 16;
    place(g, 60, 160);
    for (frame = 0; frame < 700 && t->state != MM_TORIZO_FIGHTING; ++frame) {
        idle(g, 1);
        count_sprites();
        if (t->state == MM_TORIZO_EYE && t->ticks == 6) video_dump(g, 45);
        if (t->state == MM_TORIZO_EYE && t->ticks == 110) video_dump(g, 46);
    }
    if (t->state != MM_TORIZO_FIGHTING || mm_rect_blocked(&g->world, (MmRect){210, 162, 212, 164})) return failed | 32;
    video_dump(g, 47);
    if (!plays(g, MUSIC_BOSS)) failed |= 8192;
    /* The fight: she runs around, jumps and shoots; it goes through its stages. */
    mm_smoke_sprites[0] = mm_smoke_sprites[1] = 0; mm_smoke_sprites[2] = 0xFFFF;
    out[2] = 0xFFFF;
    g->weapon.missiles_max = 10;
    random_seed = 0xACE1;
    for (frame = 0; frame < TORIZO_FRAMES; ++frame) {
        u32 start;
        u16 left, bytes, phase = frame % 70;
        s16 gap = mm_pixel(t->x) - mm_pixel(g->player.x) - 20;
        MmInput input = {.shoot_pressed = frame % 12 == 0, .shoot_held = 1, .jump_pressed = phase == 0, .jump_held = phase < 30};
        /* Near enough for the claws, and at times for the leap. */
        input.axis = frame & 256 ? (gap > 0 ? 1 : -1) : (frame / 90 & 1 ? -1 : 1);
        g->health.energy = g->health.energy_max;
        g->weapon.missiles = frame & 512 ? 10 : 0;
        if (frame < 1200) t->health = MM_TORIZO_HEALTH;
        else if (frame == 1200) t->health = MM_TORIZO_BELLY_HEALTH - 1;
        else if (frame < 1800) { if (t->health < 200) t->health = 200; }
        else if (frame == 1800) t->health = MM_TORIZO_HEADLESS_HEALTH - 1;
        else if (t->health < 60) t->health = 60;
        start = vtimer;
        game_update(g, input);
        bytes = DMA_getQueueTransferSize();
        left = scanlines_left();
        SYS_doVBlankProcess();
        if (vtimer > start + 1) { out[4] += vtimer - start - 1; left = 0; }
        if (left < out[2]) out[2] = left;
        if (left < MM_PROFILE_TIGHT) ++out[3];
        if (bytes > out[8]) out[8] = bytes;
        for (i = 0; i < MM_TORIZO_SHOT_MAX; ++i) seen |= 1 << t->shots[i].kind;
        if (t->list == MM_TORIZO_JUMP) seen |= 16;
        if (t->dripping) seen |= 64;
        if ((t->flash & 1) && t->state == MM_TORIZO_FIGHTING) { /* White all over. */
            seen |= 128;
            if (smoke_color(48 + 5) != 0xEEE || smoke_color(48 + 12) != 0xEEE) failed |= 128;
            if (frame >= 2000 && !(captured & 1)) { captured |= 1; video_dump(g, 52); }
        } else if (smoke_color(48 + 1) == 0xEEE) failed |= 128;
        if (t->headless) seen |= 32;
        for (i = 1; i < 4; ++i) /* Once each: the orbs, the waves and the claw. */
            if (!(captured & 1 << i) && t->flying && t->shots[0].kind == i && t->shots[0].age == (i == 3 ? 4 : 14)) {
                captured |= 1 << i;
                video_dump(g, 47 + i);
            }
        if (frame == 1500) video_dump(g, 51);
        if ((frame & 7) == 0) { /* Both take a frame of their own. */
            count_sprites();
            if (mm_smoke_sprites[1] > 16) ++crowded;
            if (mm_smoke_sprites[1] > out[6]) out[6] = mm_smoke_sprites[1];
            mm_smoke_sprites[1] = 0;
        }
        SYS_doVBlankProcess();
    }
    if (!plays(g, MUSIC_BOSS) || !g->music_looping) failed |= 8192;
    out[1] = frame; out[5] = mm_smoke_sprites[0]; out[7] = seen;
    if ((seen & 254) != 254 || (captured & 15) != 15) failed |= 64;
    if (out[5] > 64 || crowded > TORIZO_CROWDED || out[4] > RANDOM_MISSED) failed |= 128;
    out[9] = crowded;
    /* The end, the prizes and the door. */
    t->health = 1;
    for (frame = 0; frame < 600 && t->state == MM_TORIZO_FIGHTING; ++frame) {
        mm_torizo_hurt(t, 15);
        idle(g, 1);
    }
    g->health.energy = 50;
    for (frame = 0; frame < 600 && t->state != MM_TORIZO_BEATEN; ++frame) {
        idle(g, 1);
        if (t->state == MM_TORIZO_EXPLODING && t->ticks == 40) video_dump(g, 53);
    }
    idle(g, 20);
    if (t->state != MM_TORIZO_BEATEN || !g->drops.live || g->sealed) failed |= 256;
    video_dump(g, 54);
    idle(g, 60);
    if (!plays(g, MUSIC_CAVE)) failed |= 8192;
    place(g, 60, 112);
    g->player.facing_left = 1;
    if (shoot_door(g, 0) < 0) failed |= 512;
    idle(g, MM_DOOR_OPEN_TICKS);
    place(g, 12, 112);
    if (walk_through(g, -1) < 0 || g->room_index != ROOM_CRATERIA_14) return failed | 1024;
    /* Neither the statue nor the Torizo come back. */
    if (!game_change_room(g, ROOM_CRATERIA_15, (Vect2D_s16){24, 112}, 1) || t->state != MM_TORIZO_ABSENT ||
        mm_rect_blocked(&g->world, (MmRect){210, 162, 212, 164}) || g->item_sprites[0]) failed |= 2048;
    g->arrival_door = 0;
    place(g, 100, 160);
    idle(g, 40);
    if (g->door_locks[0].state != MM_DOOR_CLOSED) failed |= 4096;
    video_dump(g, 55);
    return failed;
}

/* Etapa 5.4: a shot kills a Zoomer (the crouch beam meets the 16x16 body); it explodes for 31 ticks, with its
   sound halfway, and leaves a drop where it was: energy when she is low, missiles when only those are missing.
   Touching it collects it, and the third one expires. */
static int drops_on_screen(Game *g)
{
    int failed = 0, kill, frame, slot, dx, dy;
    MmEnemy *e;
    if (g->room_index != ROOM_CRATERIA_1) {
        if (!game_change_room(g, ROOM_CRATERIA_1, room_crateria_1.player_initial_pos, -1)) return 2048;
        SYS_doVBlankProcess();
    }
    slot = ensure_zoomer(g);
    if (slot < 0) return 2048;
    mm_health_init(&g->health);
    mm_weapon_init(&g->weapon);
    mm_drop_init(&g->drops);
    place(g, 256, 1176);
    idle(g, 40);
    if (!g->player.grounded) failed |= 2048;
    e = &g->enemies.enemies[slot];
    for (kill = 0; kill < 3; ++kill) {
        int count = 0, killed = 0;
        MmDrop *drop;
        Sprite *sprite;
        g->health.energy = kill == 1 ? g->health.energy_max : 20;
        g->weapon.missiles = g->weapon.missiles_max - 1;
        e->active = 1; e->health = 15; e->damage = 5; e->kind = MM_ENEMY_ZOOMER;
        e->facing_left = 0; e->state = 0; e->timer = 0;
        e->x = (mm_pixel(g->player.x) + 60) * MM_UNIT; e->y = 1216 * MM_UNIT;
        e->vx = e->vy = 0; e->grounded = 1; e->flat = e->far = e->sink = e->gap = 0;
        /* A standing beam flies over a ground Zoomer; crouching puts the cannon at its body. */
        game_update(g, (MmInput){.aim_y = 1, .down_pressed = 1});
        SYS_doVBlankProcess();
        if (!g->player.crouching) failed |= 2048;
        game_update(g, (MmInput){.aim_y = 1, .shoot_pressed = 1, .shoot_held = 1});
        SYS_doVBlankProcess();
        for (frame = 0; frame < 60 && !killed; ++frame) {
            game_update(g, (MmInput){0});
            SYS_doVBlankProcess();
            killed = !e->active;
        }
        if (!killed) { failed |= 2048; continue; }
        /* The tick of the shot is the first one of the explosion. */
        for (frame = 1; frame < 31; ++frame) {
            Sprite *blast = g->effect_sprites[0];
            if (g->effects.effects[0].kind != MM_EFFECT_DEATH || g->effects.effects[0].age != frame) failed |= 2048;
            if (!blast || blast->definition != &explosion_sprite || blast->frameInd != mm_effect_frame(&g->effects.effects[0])) failed |= 4096;
            if ((frame == MM_DEATH_SOUND_AGE) != ((g->sounds & MM_SOUND_ENEMY_DEATH) != 0)) failed |= 2048;
            idle(g, 1);
        }
        if (g->effect_sprites[0]) failed |= 4096;
        slot = -1;
        for (frame = 0; frame < MM_DROP_MAX; ++frame) {
            if (!g->drops.drops[frame].active) continue;
            ++count;
            slot = frame;
        }
        if (count != 1 || slot < 0) failed |= 2048;
        if (slot >= 0) {
            int missile;
            drop = &g->drops.drops[slot];
            missile = drop->kind == MM_DROP_MISSILE;
            if (missile != (kill == 1) || (!missile && drop->kind > MM_DROP_BIG_ENERGY)) failed |= 2048;
            sprite = g->drop_sprites[slot];
            dx = drop->x; dy = drop->y;
            if (!sprite || sprite->definition != &drop_sprite || sprite->animInd != (missile ? 2 : drop->kind) ||
                sprite->x != dx - 8 - g->camera.x + 0x80 || sprite->y != dy - 8 - g->camera.y + 0x80 ||
                sprite->depth >= g->sprite->depth) failed |= 4096;
            if (kill < 2) {
                /* Pick it up: energy reaches the cap, missiles rise up to the capacity. */
                if (!missile) g->health.energy = g->health.energy_max - 2;
                place(g, dx - 20, 1184);
                game_update(g, (MmInput){0});
                SYS_doVBlankProcess();
                if (drop->active || g->drop_sprites[slot]) failed |= 8192;
                /* 8.2: each pickup has its own sound, on Samus's channel. */
                if (g->sounds != (missile ? MM_SOUND_AMMO : MM_SOUND_ENERGY)) failed |= 8192;
                if (!missile && g->health.energy != g->health.energy_max) failed |= 8192;
                if (missile && g->weapon.missiles != g->weapon.missiles_max) failed |= 8192;
            } else {
                /* The third drop ages out of its 400 ticks and disappears. */
                drop->life = 2;
                idle(g, 5);
                if (drop->active || g->drop_sprites[slot]) failed |= 16384;
            }
        }
        idle(g, 20);
        if (!g->player.grounded) failed |= 2048;
    }
    mm_health_init(&g->health);
    mm_weapon_init(&g->weapon);
    idle(g, 20);
    return failed;
}

int main(bool hardReset)
{
    static Game g;
    int frame, failed = 0, start, after_right = 0, after_left = 0, jumped = 0, poses_seen = 0;
    static u8 rows_seen[PLAYER_ANIM_COUNT];
    int kept = 0, stood = 0, released = 0, morphed = 0, unmorphed = 0, spin_sound = 0, beam_sound = 0, music = 0;
    int morph_frames = 0, unmorph_frames = 0;
    int hitboxes_seen = 0;
    MmBody saved_player;
    /* A standing jump shows its takeoff, rise, fall and landing; a jump from a run spins and lands spinning. */
    const int standing_jump_poses = 1 << MM_POSE_TAKEOFF | 1 << MM_POSE_JUMP_UP |
                                    1 << MM_POSE_FALL | 1 << MM_POSE_LAND;
    const int spin_jump_poses = 1 << MM_POSE_SPIN | 1 << MM_POSE_SPIN_LAND;
    const int crouch_poses = 1 << MM_POSE_CROUCH_DOWN | 1 << MM_POSE_CROUCH | 1 << MM_POSE_STAND_UP;
    const int ball_poses = 1 << MM_POSE_MORPH | 1 << MM_POSE_BALL | 1 << MM_POSE_UNMORPH;
    (void)hardReset;
    mm_smoke_begin();
    if (!room_catalog_valid() || !game_init(&g, MM_SMOKE_ROOM)) {
        mm_smoke_result = 2;
        VDP_drawText("SMOKE INIT FAIL", 1, 1);
        mm_smoke_finish();
    }
#if MM_SMOKE_ROOM == ROOM_CRATERIA_2
    /* Separate smoke build: prove room 2 loads its art, spawn and collision in production code. */
    VDP_setWindowVPos(FALSE, 2);
    VDP_setTextPlane(WINDOW);
    VDP_drawText("CRATERIA 2 LOADED", 1, 0);
    for (frame = 0; frame < 60; ++frame) {
        game_update(&g, (MmInput){0});
        SYS_doVBlankProcess();
    }
    failed = g.room != room_get(ROOM_CRATERIA_2) ||
        g.world.tiles != room_crateria_2.map_collision ||
        g.world.columns != room_crateria_2.map_width / MM_TILE ||
        g.world.rows != room_crateria_2.map_height / MM_TILE ||
        mm_blocked(&g.world, &g.player, mm_pixel(g.player.x), mm_pixel(g.player.y));
    {
        /* VDP readback of six views of the room (scene-vram.bin / scene-headers.bin; see docs/BUILD.md). */
        static const s16 views[][2] = {{0, 0}, {128, 0}, {256, 0}, {0, 32}, {128, 32}, {256, 32}};
        for (frame = 0; frame < 6; ++frame) {
            place(&g, views[frame][0] + 108, views[frame][1] + 84);
            game_update(&g, (MmInput){0});
            SYS_doVBlankProcess();
            game_update(&g, (MmInput){0});
            SYS_doVBlankProcess();
            video_dump(&g, frame);
        }
    }
    VDP_drawText(failed ? "SMOKE FAIL" : "SMOKE PASS", 1, 1);
    mm_smoke_failure = failed ? 1 : 0;
    mm_smoke_result = failed ? 2 : 1;
    mm_smoke_finish();
#endif
    if (g.player.can_morph || mm_owned(&g.progress, MM_ITEM_BOMBS)) mm_smoke_world_failure |= 64;
    /* The movement checks need open floor: a new game starts on the ship. */
    place(&g, 256, 1176);
    g.progress.abilities |= 1 << MM_ITEM_MORPH_BALL;
    mm_progress_apply(&g.progress, &g.player, &g.weapon);
    game_update(&g, (MmInput){0});
    SYS_doVBlankProcess();
    g.frame = 0;
    if (part(MM_SMOKE_PLAYER)) {
    mm_smoke_hud_failure = hud_status(&g);
    start = g.player.x;
    for (frame = 0; frame < 760; ++frame) {
        MmInput input = {0};
        if (frame >= 60 && frame < 180) input.axis = 1;
        if (frame >= 180 && frame < 300) input.axis = -1;
        if (frame >= 380 && frame < 420) input.axis = 1;
        /* Jumps hold the button: letting go during the takeoff keeps the body on the ground. The holds
           are short so the standing jump lands before 380 and the spin jump before 445. */
        input.jump_pressed = frame == 330 || frame == 400;
        input.jump_held = (frame >= 330 && frame < 345) || (frame >= 400 && frame < 410);
        /* A shot on the ground plays the beam sound (channel 3); the spin jump at 400 loops channel 2. */
        input.shoot_pressed = input.shoot_held = frame == 470;
        input.aim_y = frame >= 445 && frame < 460;
        if (frame >= 350 && frame < 355) input.aim_y = 1;
        if (frame == 465) input.aim_y = -1;
        /* Crouch persists after both a tap and a long hold. Up stands up.
           Ball: down twice morphs; up unmorphs to crouch, another up stands up. */
        if (frame >= 480 && frame < 483) input.aim_y = 1;
        if (frame == 540) input.aim_y = -1;
        if (frame >= 560 && frame < 580) input.aim_y = 1;
        if (frame == 590) input.aim_y = -1;
        if (frame >= 600 && frame < 603) input.aim_y = 1;
        if (frame >= 606 && frame < 609) input.aim_y = 1;
        if (frame == 621) input.aim_y = -1;
        input.down_pressed = frame == 480 || frame == 600 || frame == 606;
        input.up_pressed = frame == 465 || frame == 540 || frame == 590 || frame == 621 || frame == 650;
        /* Aiming (3.2.5): up held standing, a walk while shooting, a walk aiming up-forward, then a
           short running jump with a shot (the shot stops the spin) still aiming up-forward. */
        if (frame >= 650 && frame < 670) input.aim_y = -1;
        if (frame >= 680 && frame < 700) { input.axis = -1; input.shoot_held = frame >= 690; }
        input.shoot_pressed |= frame == 680 || frame == 722;
        if (frame >= 700 && frame < 740) { input.axis = 1; input.aim_y = -1; }
        input.jump_pressed |= frame == 720;
        input.jump_held |= frame >= 720 && frame < 726;
        if (frame >= 722 && frame < 726) input.shoot_held = 1;
        game_update(&g, input);
        {
            int height = g.player.hitbox.bottom - g.player.hitbox.top;
            if (!g.player.samus_hitboxes || g.player.hitbox.right - g.player.hitbox.left != 10) failed |= 16384;
            if (height == 42) hitboxes_seen |= 1;
            if (height == 38) hitboxes_seen |= 2;
            if (height == 24) hitboxes_seen |= 4;
            if (height == 32) hitboxes_seen |= 8;
            if (height == 14) hitboxes_seen |= 16;
            if (height == 20) hitboxes_seen |= 32;
        }
        if (frame == 100) music = XGM2_isPlayingPCM(SOUND_PCM_CH1_MSK) != 0;
        if (frame == 405) spin_sound = XGM2_isPlayingPCM(SOUND_PCM_CH2_MSK) != 0;
        if (frame == 472) beam_sound = XGM2_isPlayingPCM(SOUND_PCM_CH3_MSK) != 0;
        if (frame == 179) after_right = g.player.x;
        if (frame == 299) after_left = g.player.x;
        if (frame == 539) kept = g.player.crouching;
        if (frame == 559) stood = !g.player.crouching;
        if (frame == 589) released = g.player.crouching;
        if (frame == 620) morphed = g.player.ball;
        if (frame == 639) unmorphed = !g.player.ball && g.player.crouching;
        if ((g.animation & ~1) == PLAYER_ANIM_MORPH_R) morph_frames |= 1 << g.sprite->frameInd;
        if ((g.animation & ~1) == PLAYER_ANIM_UNMORPH_R) unmorph_frames |= 1 << g.sprite->frameInd;
        if (g.player.jumped) jumped = 1;
        poses_seen |= 1 << g.player.pose;
        rows_seen[g.animation] = 1;
        if (g.camera.y != 1024 || mm_blocked(&g.world, &g.player,
            mm_pixel(g.player.x), mm_pixel(g.player.y))) failed |= 1;
        SYS_doVBlankProcess();
    }
    if (after_right <= start || after_left >= after_right || !jumped || !g.player.grounded) failed |= 2;
    if ((poses_seen & standing_jump_poses) != standing_jump_poses) failed |= 4;
    if ((poses_seen & spin_jump_poses) != spin_jump_poses) failed |= 8;
    if ((poses_seen & crouch_poses) != crouch_poses) failed |= 16;
    if ((poses_seen & ball_poses) != ball_poses) failed |= 32;
    if (!kept || !stood || !released || !morphed || !unmorphed) failed |= 64;
    if (morph_frames != 3 || unmorph_frames != 3) failed |= 128;
    if (hitboxes_seen != 63) failed |= 16384;
    if (!spin_sound || !beam_sound || !music) failed |= 256;
    if (!rows_seen[PLAYER_ANIM_AIM_UP_R] || !rows_seen[PLAYER_ANIM_WALK_SHOOT_L] ||
        !rows_seen[PLAYER_ANIM_WALK_AIM_UP_R] || !rows_seen[PLAYER_ANIM_JUMP_AIM_DIAG_UP_R]) failed |= 512;
    /* PAL adds one tick in every five game_update calls: 760 calls become 912 ticks. */
    if (g.frame != 760 + (SYS_isPAL() ? 152 : 0)) failed |= 1024;
    /* Both facings keep the normal-jump strip throughout descent, with no frame loop. */
    {
        int side;
        for (side = 0; side < 2; ++side) {
            int seen = 0, last = 0;
            g.player.facing_left = side;
            for (frame = 0; frame < 110; ++frame) {
                game_update(&g, (MmInput){.jump_pressed = frame == 0, .jump_held = 1});
                if (g.player.pose == MM_POSE_FALL && !g.player.falling) {
                    if (g.animation != PLAYER_ANIM_JUMP_UP_R + side ||
                        g.sprite->frameInd != g.player.jump_frame || g.player.jump_frame < last) failed |= 2048;
                    last = g.player.jump_frame;
                    seen |= 1 << last;
                }
                SYS_doVBlankProcess();
            }
            if ((seen & 60) != 60 || !g.player.grounded) failed |= 2048;
        }
    }
    /* 3.3.1: stationary diagonal poses, muzzle and beam direction on the target. */
    {
        int side, down, crouch;
        saved_player = g.player;
        for (side = 0; side < 2; ++side) for (down = 0; down < 2; ++down)
            for (crouch = 0; crouch < 2; ++crouch) {
                u16 expected;
                place(&g, mm_pixel(g.player.x),
                              mm_pixel(g.player.y) + g.player.hitbox.bottom - 48);
                game_update(&g, (MmInput){0});
                g.player.facing_left = side;
                if (crouch) game_update(&g, (MmInput){.aim_y = 1, .down_pressed = 1});
                mm_weapon_init(&g.weapon);
                game_update(&g, (MmInput){.aim_diagonal = down ? 1 : -1,
                                         .shoot_held = 1, .shoot_pressed = 1});
                expected = (crouch ? (down ? PLAYER_ANIM_CROUCH_AIM_DIAG_DOWN_R : PLAYER_ANIM_CROUCH_AIM_DIAG_UP_R) :
                                    (down ? PLAYER_ANIM_AIM_DIAG_DOWN_R : PLAYER_ANIM_AIM_DIAG_UP_R)) + side;
                if (g.animation != expected || g.player.crouching != crouch || g.player.vx ||
                    !g.weapon.fired || (g.weapon.beams[0].vx < 0) != side ||
                    (g.weapon.beams[0].vy > 0) != down) failed |= 1UL << 22;
                SYS_doVBlankProcess();
                game_update(&g, (MmInput){0});
                if (g.player.aim != MM_AIM_FORWARD) failed |= 1UL << 22;
            }
        g.player = saved_player;
        mm_weapon_init(&g.weapon);
    }
    }
    if (part(MM_SMOKE_MOVES)) {
    idle(&g, 60);
    if (moonwalk(&g)) failed |= 4096;
    if (shooting_landings(&g)) failed |= 4096; /* Shared animation regression group. */
    if (turns(&g)) failed |= 4096;
    if (wall_jump_animation(&g)) failed |= 1UL << 31;
    if (beam_motion()) failed |= 32768;
    /* A downward beam just above the floor must render all five impact frames, then hide. */
    mm_weapon_init(&g.weapon);
    g.weapon.beams[0] = (MmBeam){.active = 1, .x = g.player.x + 20 * MM_UNIT,
        .y = g.player.y + (g.player.hitbox.bottom - 8) * MM_UNIT,
        .vy = 12 * MM_UNIT, .life = 60}; /* Fast fixture also exercises swept collision. */
    game_update(&g, (MmInput){0});
    if (!g.weapon.beams[0].impact_ticks ||
        g.beam_sprites[0]->definition != &beam_impact_sprite) failed |= 8192;
    {
        int impact_frames = 0;
        for (frame = 0; frame < MM_IMPACT_TICKS; ++frame) {
            if (g.weapon.beams[0].impact_ticks)
                impact_frames |= 1 << g.beam_sprites[0]->frameInd;
            SYS_doVBlankProcess();
            game_update(&g, (MmInput){0});
        }
        if (impact_frames != 31 || g.weapon.beams[0].impact_ticks) failed |= 8192;
    }
    if (jump_performance(&g)) failed |= 65536;
    if (spin_alternate(&g) || spin_pace(&g)) failed |= 1UL << 25;
    }
    if (part(MM_SMOKE_PROFILE_A) && frame_profile(&g, 0, 5)) mm_smoke_world_failure |= 16384;
    if (part(MM_SMOKE_PROFILE_B) && frame_profile(&g, 5, 11)) mm_smoke_world_failure |= 16384;
    if (part(MM_SMOKE_PROFILE_C) && frame_profile(&g, 11, 13)) mm_smoke_world_failure |= 16384;
    if (part(MM_SMOKE_PROFILE_D) && frame_profile(&g, 13, 16)) mm_smoke_world_failure |= 16384;
    if (part(MM_SMOKE_PROFILE_E) && frame_profile(&g, 16, 24)) mm_smoke_world_failure |= 16384;
    if (part(MM_SMOKE_PROFILE_F) && frame_profile(&g, 24, MM_PROFILE_SCENARIOS)) mm_smoke_world_failure |= 16384;
    if (part(MM_SMOKE_RANDOM_A) && random_play(&g, 0, 5, mm_smoke_random[0])) mm_smoke_world_failure |= 16384;
    if (part(MM_SMOKE_RANDOM_B) && random_play(&g, 5, 11, mm_smoke_random[1])) mm_smoke_world_failure |= 16384;
    if (part(MM_SMOKE_RANDOM_C) && random_play(&g, 11, 18, mm_smoke_random[2])) mm_smoke_world_failure |= 16384;

    if (part(MM_SMOKE_ROOMS)) failed |= room_transitions(&g) << 17; /* Bits 17-30: which room/door check failed. */
    if (part(MM_SMOKE_SPRITES) && sprite_budget(&g)) mm_smoke_enemy_failure |= 32768;
    if (part(MM_SMOKE_VIDEO)) {
        game_change_room(&g, ROOM_CRATERIA_1, room_crateria_1.player_initial_pos, -1);
        room_video(&g);
        if (!game_change_room(&g, ROOM_CRATERIA_7, (Vect2D_s16){364, 150}, -1))
            mm_smoke_world_failure |= 4096;
        else {
            idle(&g, 40);
            video_dump(&g, 11);
        }
        if (!game_change_room(&g, ROOM_CRATERIA_8, (Vect2D_s16){184, 100}, -1))
            mm_smoke_world_failure |= 4096;
        else {
            idle(&g, 8);
            video_dump(&g, 20);
            place(&g, 280, 116);
            for (frame = 0; frame < 60 && !g.player.wet; ++frame) idle(&g, 1);
            idle(&g, 8);
            video_dump(&g, 21);
            idle(&g, 200);
            idle(&g, 128 - (g.frame & 127) + 24);
            video_dump(&g, 22);
        }
        if (!game_change_room(&g, ROOM_CRATERIA_6, (Vect2D_s16){684, 112}, -1))
            mm_smoke_world_failure |= 4096;
        else {
            g.player.facing_left = FALSE;
            idle(&g, 12);
            video_dump(&g, 12);
            if (shoot_door(&g, 1) < 0 || walk_through(&g, 1) < 0 || g.room_index != ROOM_CRATERIA_9)
                mm_smoke_world_failure |= 4096;
            idle(&g, 8);
            video_dump(&g, 13);
            if (!room_loaded(&g) || !reopen(&g, 0, -1) || walk_through(&g, -1) < 0 || g.room_index != ROOM_CRATERIA_6)
                mm_smoke_world_failure |= 4096;
            if (game_change_room(&g, ROOM_CRATERIA_9, (Vect2D_s16){24,112}, -1)) {
                static Pause station_pause;
                int step;
                if (g.progress.abilities & MM_CRATERIA_MAP) mm_smoke_world_failure |= 4096;
                for (step = 0; step < 90; ++step) {
                    game_update(&g, (MmInput){.axis = 1});
                    SYS_doVBlankProcess();
                }
                if (!(g.progress.abilities & MM_CRATERIA_MAP)) mm_smoke_world_failure |= 4096;
                video_dump(&g, 14);
                pause_open(&station_pause, &g);
                SYS_doVBlankProcess();
                video_dump(&g, 15);
                pause_close(&station_pause, &g);
            } else mm_smoke_world_failure |= 4096;
            /* The ledge here is 16 px higher than the door sill. */
            if (!game_change_room(&g, ROOM_CRATERIA_3, (Vect2D_s16){60,96}, -1)) mm_smoke_world_failure |= 4096;
            else {
                g.player.facing_left = TRUE;
                idle(&g, 15);
                video_dump(&g, 16);
                if (shoot_door(&g, 0) < 0) mm_smoke_world_failure |= 1;
                idle(&g, MM_DOOR_OPEN_TICKS);
                if (walk_through(&g, -1) < 0 || g.room_index != ROOM_CRATERIA_10)
                    mm_smoke_world_failure |= 2;
                idle(&g, 8);
                video_dump(&g, 17);
                if (!room_loaded(&g) || !g.item_sprites[0]) mm_smoke_world_failure |= 4;
                if (!reopen(&g, 0, 1) || walk_through(&g, 1) < 0 || g.room_index != ROOM_CRATERIA_3) mm_smoke_world_failure |= 8;
                if (!game_change_room(&g, ROOM_CRATERIA_10, (Vect2D_s16){1360, 112}, -1))
                    mm_smoke_world_failure |= 16;
                idle(&g, 30);
                video_dump(&g, 18);
                if (g.camera.x != 1280 || g.statue_scroll) mm_smoke_world_failure |= 32;
                g.progress.abilities |= 1 << MM_ITEM_BOMBS | 1 << MM_ITEM_MORPH_BALL;
                mm_progress_apply(&g.progress, &g.player, &g.weapon);
                for (frame = 0; frame < 2; ++frame) {
                    game_update(&g, (MmInput){.down_pressed = 1, .aim_y = 1});
                    SYS_doVBlankProcess();
                    idle(&g, 5);
                }
                if (!g.player.ball) mm_smoke_world_failure |= 64;
                /* Clear the left lip of the 32 px opening before falling in. */
                for (frame = 0; frame < 3; ++frame) {
                    game_update(&g, (MmInput){.axis = 1});
                    SYS_doVBlankProcess();
                }
                game_update(&g, (MmInput){.shoot_pressed = 1});
                SYS_doVBlankProcess();
                idle(&g, 120);
                if (!g.broken_blocks[12] || g.statue_scroll) mm_smoke_world_failure |= 128;
                /* The bomb launches the ball. Check the landing, not a frame in mid-air. */
                for (frame = 0; frame < 30 && !g.player.grounded; ++frame) idle(&g, 1);
                if (!g.player.grounded || mm_pixel(g.player.y) + g.player.hitbox.bottom != 208)
                    mm_smoke_world_failure |= 2048;
                for (frame = 0; frame < 12; ++frame) {
                    game_update(&g, (MmInput){.axis = -1});
                    SYS_doVBlankProcess();
                }
                game_update(&g, (MmInput){.shoot_pressed = 1});
                SYS_doVBlankProcess();
                idle(&g, 120);
                for (frame = 0; frame < 45; ++frame) {
                    int last = g.camera.x;
                    game_update(&g, (MmInput){.axis = -1});
                    SYS_doVBlankProcess();
                    if (last - g.camera.x > MM_CAMERA_STEP) mm_smoke_world_failure |= 256;
                }
                if (!g.broken_blocks[13]) mm_smoke_world_failure |= 512;
                if (!g.statue_scroll || g.camera.x >= 1280) mm_smoke_world_failure |= 1024;
                if (!game_change_room(&g, ROOM_CRATERIA_10, (Vect2D_s16){60,112}, -1))
                    mm_smoke_world_failure |= 2048;
                idle(&g, 18);
                video_dump(&g, 19);
                if (g.enemies.count != 2 || !g.enemy_sprites[1] || g.enemy_sprites[1]->definition != &zebbo_sprite ||
                    g.enemies.enemies[1].state != MM_ENEMY_STATE_PREPARE) mm_smoke_world_failure |= 8192;
                if (!g.enemies.maws || g.enemies.enemies[0].kind != MM_ENEMY_MAW ||
                    g.enemies.enemies[0].state != MM_MAW_ATTACK || !g.enemy_sprites[0])
                    mm_smoke_world_failure |= 4096;
                for (frame = 0; frame < MAW_PARTS; ++frame)
                    if (!g.maw_sprites[frame]) mm_smoke_world_failure |= 4096;
                /* Kill the Zebbo on the rise. Full supplies, then a collected and an expired drop. */
                g.enemies.enemies[0].active = 0;
                for (frame = 0; frame < 3; ++frame) {
                    MmEnemy *z = &g.enemies.enemies[1];
                    mm_health_init(&g.health);
                    mm_weapon_init(&g.weapon);
                    if (frame) g.health.energy = 10;
                    idle(&g, frame ? 36 : 18);
                    g.weapon.beams[0] = (MmBeam){.active = 1, .x = z->x + 8 * MM_UNIT,
                        .y = z->y + 8 * MM_UNIT, .vx = MM_UNIT, .life = 5, .damage = 30};
                    idle(&g, 31);
                    if (z->active || g.drops.live != !!frame) mm_smoke_world_failure |= 16384;
                    if (frame) {
                        MmDrop *d = &g.drops.drops[0];
                        idle(&g, 65);
                        if (z->active || !d->active) mm_smoke_world_failure |= 16384;
                        if (frame == 1) {
                            d->x = mm_pixel(g.player.x) + 20;
                            d->y = mm_pixel(g.player.y) + 27;
                        } else d->life = 1;
                        idle(&g, 1);
                    }
                    if (g.drops.live || z->timer != 64) mm_smoke_world_failure |= 32768;
                    idle(&g, 64);
                    if (!z->active || z->health != 30 || z->y != z->home_y) mm_smoke_world_failure |= 32768;
                }
            }
        }
        mm_smoke_climb = climb(&g);
        mm_smoke_routes = routes(&g);
        if (mm_smoke_climb || mm_smoke_routes) mm_smoke_world_failure |= 4096;
    }
    if (part(MM_SMOKE_RANDOM_D) && random_play(&g, 18, ROOM_COUNT, mm_smoke_random[3])) mm_smoke_world_failure |= 16384;
    if (part(MM_SMOKE_BRINSTAR)) {
        game_close(&g);
        if (!game_init(&g, ROOM_CRATERIA_1)) mm_smoke_world_failure |= 4096;
        mm_smoke_brinstar = brinstar(&g);
        if (mm_smoke_brinstar) mm_smoke_world_failure |= 4096;
        mm_smoke_doors = doors_and_ship(&g);
        if (mm_smoke_doors) mm_smoke_world_failure |= 4096;
    }
    if (part(MM_SMOKE_TORIZO)) {
        game_close(&g);
        if (!game_init(&g, ROOM_CRATERIA_1)) mm_smoke_world_failure |= 4096;
        mm_smoke_torizo[0] = torizo_fight(&g);
        if (mm_smoke_torizo[0]) mm_smoke_world_failure |= 4096;
    }
    if (part(MM_SMOKE_MENUS)) {
        mm_smoke_menus = menus(&g);
        if (mm_smoke_menus) mm_smoke_world_failure |= 32768;
    }
    if (part(MM_SMOKE_COMBAT)) {
        if (missile_weapon(&g)) failed |= 1UL << 27;
        mm_smoke_enemy_failure |= enemy_walker(&g);
        mm_smoke_enemy_failure |= contact_damage(&g);
        mm_smoke_enemy_failure |= drops_on_screen(&g);
    }
    if (part(MM_SMOKE_WORLD)) {
        if (spikes(&g) || item_pickups(&g)) mm_smoke_world_failure |= 1;
        if (upgrades(&g)) mm_smoke_world_failure |= 2;
        if (bomb_blocks(&g)) mm_smoke_world_failure |= 4;
        if (suit_palettes(&g)) mm_smoke_world_failure |= 8;
        mm_smoke_world_failure |= beam_upgrades(&g) << 4;
        if (map_follows(&g)) mm_smoke_world_failure |= 4096;
        if (spin_upgrades(&g)) mm_smoke_world_failure |= 2048;
        if (saving(&g)) mm_smoke_world_failure |= 8192;
        if (pausing(&g)) mm_smoke_world_failure |= 32768;
    }
    /* CPU text writes must not race the sprite/scroll DMA in VBlank. */
    SYS_disableInts();
    /* Window plane keeps the result on screen; plane A scrolls with the camera. */
    VDP_setWindowVPos(FALSE, 2);
    VDP_setTextPlane(WINDOW);
    VDP_drawText(failed ? "SMOKE FAIL" : "SMOKE PASS", 1, 0);
    VDP_drawText("MOVE L/R JUMP CAMERA", 1, 1);
    SYS_enableInts();
    mm_smoke_failure = failed;
    mm_smoke_result = failed || mm_smoke_hud_failure || mm_smoke_enemy_failure || mm_smoke_world_failure ? 2 : 1;
    mm_smoke_finish();
    return 0;
}
