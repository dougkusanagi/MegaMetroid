#include "game.h"
#include "resources.h"
#include "player_anim.h"
#include "world_map.h"
#include "item_art.h"
#include "savefile.h"
#include "pause.h"
#include "water.h"
#include "music.h"

#define ROOM_FADE_FRAMES 20
#define VIEW_WIDTH 256
#define VIEW_HEIGHT 224
/* The 64x64 frame has the body on column 32 and the feet on row 58. These offsets put
   the body on the hitbox centre (x + 20) and the feet on its bottom row (y + 47). */
#define SAMUS_DRAW_X 12
#define SAMUS_DRAW_Y 11
#define SAMUS_FEET 48 /* Of a standing Samus, from her top. */

/* Both definitions reserve four tiles, so switching to an impact never reallocates VRAM. */
static SpriteDefinition beam_definition, ice_definition;
static SpriteDefinition bomb_definition; /* The same trick for the fuse and its blast. */
static const room_def *occlusion_room;
static const u8 *occlusion_broken; /* Game.broken_blocks, for the map callback. */
static u8 patched_rows[32], patched_columns[32]; /* A bit for each 16 px of a room of up to 4096: a door frame crosses it. */
static bool map_wide_blocks, map_wide_cells; /* The room has more than 256 blocks of 128 px; or of 16 px. */
static u16 occlusion_frames[MM_ROOM_MAX_DOORS * 2], occlusion_count; /* Tile of the corner of each sideways door. */
static bool occlusion_holes; /* Whether any of them is broken: a room may have dozens, and MAP calls back up to 8 times a frame. */

/* Build with -DMM_DEBUG_OVERLAY=1 to draw position, velocity, floor and foot tiles. */
#ifndef MM_DEBUG_OVERLAY
#define MM_DEBUG_OVERLAY 0
#endif
#define OVERLAY_ROWS 4

/* Playtest build with -DMM_TEST_ITEMS=1: a new game starts with Morph Ball, bombs and missiles. */
#ifndef MM_TEST_ITEMS
#define MM_TEST_ITEMS 0
#endif

/* Window text while Samus is at an open door whose room is not built yet. */
#define DOOR_NOT_BUILT_TEXT "SALA AINDA EM CONSTRUCAO"

/* Down at the ship takes her in: it refills her and saves. The save station only saves, with her standing there. */
#define SAVED_TEXT "JOGO SALVO"
#define NOT_SAVED_TEXT "NAO FOI POSSIVEL SALVAR"
typedef struct { u16 room; s16 x, y, reach; } Station; /* x: its centre; y: Samus's top, standing there. */
static const Station stations[MM_STATION_COUNT] = {
    {ROOM_CRATERIA_1, 1153, 1064, 16}, {ROOM_CRATERIA_12, 96, 128, 16}
};

#define LATE_LINE 130 /* Of the picture, when the bar is about to be drawn: it takes up to 45, and the sprites after it 35. */
#define LATEST_LINE 148 /* The same, once it has waited for HUD_WAIT_TICKS. */
#define HUD_WAIT_TICKS 8
#define HUD_WAIT_LIMIT 30 /* Then it goes in, whatever the frame has. */
#define ITEM_MESSAGE_TICKS 180
#define ITEM_NAME_TICKS 30 /* The name of an item, after the pause it makes. */
const char *const game_item_names[MM_ITEM_COUNT] = {
    "TANQUE DE ENERGIA", "MISSEIS", "SUPER MISSEIS", "MORFOSFERA", "BOMBAS", "BOTAS DE SALTO ALTO",
    "TRAJE VARIA", "RAIO CARREGADO", "RAIO DE GELO", "RAIO DE ONDA", "SALTO ESPACIAL", "ATAQUE GIRATORIO"
};

#if MM_DEBUG_OVERLAY
/* Q24.8 as fixed-width signed text with two decimals, e.g. "+ 2.75". */
static void fix_text(char *out, int value)
{
    int a = value < 0 ? -value : value;
    sprintf(out, "%c%4d.%02d", value < 0 ? '-' : '+', a / MM_UNIT, a % MM_UNIT * 100 / MM_UNIT);
}

/* Foot tiles are the tiles just below the hitbox corners: 0 solid, 1 air, 2/3 slopes, 4/5 ceilings. */
static void draw_debug_overlay(const Game *g)
{
    char x[12], y[12], vx[12], vy[12], line[40];
    int left = mm_pixel(g->player.x) + g->player.hitbox.left;
    int right = mm_pixel(g->player.x) + g->player.hitbox.right - 1;
    int foot_row = (mm_pixel(g->player.y) + g->player.hitbox.bottom) / MM_TILE;
    fix_text(x, g->player.x); fix_text(y, g->player.y);
    fix_text(vx, g->player.vx); fix_text(vy, g->player.vy);
    sprintf(line, "X %s  Y %s", x, y);
    VDP_drawText(line, 0, 0);
    sprintf(line, "VX %s  VY %s", vx, vy);
    VDP_drawText(line, 0, 1);
    sprintf(line, "%-6s %s", mm_state_name(g->player.state), g->player.grounded ? "GROUND" : "AIR   ");
    VDP_drawText(line, 0, 2);
    sprintf(line, "FOOT L %d R %d  MUSIC %s", mm_tile(&g->world, left / MM_TILE, foot_row),
            mm_tile(&g->world, right / MM_TILE, foot_row), g->music_looping ? "LOOP " : "INTRO");
    VDP_drawText(line, 0, 3);
}
#endif

/* Right-facing row of the body's pose with no aim or shot. */
static u16 plain_row(const MmBody *p)
{
    switch (p->pose) {
    case MM_POSE_TAKEOFF: return PLAYER_ANIM_TAKEOFF_R;
    case MM_POSE_JUMP_UP: return PLAYER_ANIM_JUMP_UP_R;
    case MM_POSE_FALL: return p->falling ? PLAYER_ANIM_FALL_R : PLAYER_ANIM_JUMP_UP_R;
    case MM_POSE_SPIN: return PLAYER_ANIM_SPIN_R;
    case MM_POSE_WALL_KICK: return p->jump_frame < 2 ? PLAYER_ANIM_WALL_KICK_R : PLAYER_ANIM_SPIN_R;
    case MM_POSE_LAND: return PLAYER_ANIM_LAND_R;
    case MM_POSE_SPIN_LAND: return PLAYER_ANIM_SPIN_LAND_R;
    case MM_POSE_CROUCH_DOWN: return PLAYER_ANIM_CROUCH_DOWN_R;
    case MM_POSE_CROUCH: return PLAYER_ANIM_CROUCH_R;
    case MM_POSE_STAND_UP: return PLAYER_ANIM_STAND_UP_R;
    case MM_POSE_MORPH: return PLAYER_ANIM_MORPH_R;
    case MM_POSE_BALL: return PLAYER_ANIM_BALL_R;
    case MM_POSE_UNMORPH: return PLAYER_ANIM_UNMORPH_R;
    default: return p->vx ? PLAYER_ANIM_WALK_R : PLAYER_ANIM_STAND_R;
    }
}

/* Row of the body on screen, facing included (the left row is the right row + 1). Aiming or
   shooting replaces the plain pose, one-shot poses included, except for the ball and its
   transitions, the spin and the wall kick. */
static u16 player_row(const MmBody *p)
{
    /* Air rows by aim, as {rising, falling}: forward (shooting), up, up-forward, down, down-forward. */
    static const u16 air[5][2] = {
        {PLAYER_ANIM_JUMP_SHOOT_R, PLAYER_ANIM_FALL_SHOOT_R},
        {PLAYER_ANIM_JUMP_AIM_UP_R, PLAYER_ANIM_FALL_AIM_UP_R},
        {PLAYER_ANIM_JUMP_AIM_DIAG_UP_R, PLAYER_ANIM_FALL_AIM_DIAG_UP_R},
        {PLAYER_ANIM_JUMP_AIM_DOWN_R, PLAYER_ANIM_FALL_AIM_DOWN_R},
        {PLAYER_ANIM_JUMP_AIM_DIAG_DOWN_R, PLAYER_ANIM_FALL_AIM_DIAG_DOWN_R},
    };
    u16 side = p->facing_left ? 1 : 0, row;
    bool up = p->aim == MM_AIM_UP || p->aim == MM_AIM_DIAG_UP;
    if (p->moonwalk_ticks)
        return (p->aim == MM_AIM_DIAG_UP ? PLAYER_ANIM_MOONWALK_AIM_UP_R :
                p->aim == MM_AIM_DIAG_DOWN ? PLAYER_ANIM_MOONWALK_AIM_DOWN_R :
                PLAYER_ANIM_MOONWALK_R) + side;
    if (p->pose == MM_POSE_LAND && p->aim == MM_AIM_FORWARD && p->shoot_pose_timer)
        return PLAYER_ANIM_LAND_SHOOT_R + side;
    /* Turn strips are indexed by the OLD facing. Aim/shoot keep their cannon pose,
       and a ball, spin or wall kick keeps its own animation. */
    /* A jump from a frontal moonwalk keeps the BF/C0 turn pose even with the shot
       held (the shot is released over the transition). */
    if (p->turn_pose_ticks && !p->ball && !p->spin_jumping && p->pose != MM_POSE_WALL_KICK &&
        p->pose != MM_POSE_UNMORPH && (p->moonwalk_jump ||
        (p->aim == MM_AIM_FORWARD && !p->shoot_pose_timer)))
        return (p->grounded ? PLAYER_ANIM_TURN_R : PLAYER_ANIM_TURN_AIR_R) + p->turn_pose_left;
    if ((p->aim == MM_AIM_FORWARD && !p->shoot_pose_timer) || p->ball || p->pose == MM_POSE_UNMORPH ||
        p->pose == MM_POSE_SPIN || p->pose == MM_POSE_WALL_KICK)
        row = plain_row(p);
    else if (p->grounded && p->crouching)
        row = p->aim == MM_AIM_DIAG_UP ? PLAYER_ANIM_CROUCH_AIM_DIAG_UP_R :
              p->aim == MM_AIM_DIAG_DOWN ? PLAYER_ANIM_CROUCH_AIM_DIAG_DOWN_R :
              up ? PLAYER_ANIM_CROUCH_AIM_UP_R : PLAYER_ANIM_CROUCH_R;
    else if (p->grounded && p->vx)
        row = p->aim == MM_AIM_DIAG_UP ? PLAYER_ANIM_WALK_AIM_UP_R :
              p->aim == MM_AIM_DIAG_DOWN ? PLAYER_ANIM_WALK_AIM_DOWN_R :
              p->aim == MM_AIM_UP ? PLAYER_ANIM_AIM_UP_R : PLAYER_ANIM_WALK_SHOOT_R;
    else if (p->grounded)
        row = p->aim == MM_AIM_DIAG_UP ? PLAYER_ANIM_AIM_DIAG_UP_R :
              p->aim == MM_AIM_DIAG_DOWN ? PLAYER_ANIM_AIM_DIAG_DOWN_R :
              up ? PLAYER_ANIM_AIM_UP_R : PLAYER_ANIM_STAND_R;
    else
        row = air[p->aim][p->vy < 0 ? 0 : 1];
    return row + side;
}

/* What the plain drawing turns into with low energy or the spin upgrades. The screw wins over the space jump, and
   covered by water she has neither. */
static u16 samus_row(const Game *g)
{
    u16 row = player_row(&g->player), side = row & 1;
    if (g->front) return mm_has(&g->progress, MM_ITEM_VARIA) ? PLAYER_ANIM_FRONT_L : PLAYER_ANIM_FRONT_R;
    if (g->player.stun && !g->player.ball) return PLAYER_ANIM_KNOCKBACK_R + (g->player.facing_left ? 1 : 0);
    switch (row - side) {
    case PLAYER_ANIM_STAND_R:
        return g->health.energy < MM_LOW_ENERGY && !g->player.shoot_pose_timer ? PLAYER_ANIM_LOW_HEALTH_R + side : row;
    case PLAYER_ANIM_CROUCH_R:
        return g->health.energy < MM_LOW_ENERGY && !g->player.shoot_pose_timer ? PLAYER_ANIM_CROUCH_LOW_HEALTH_R + side : row;
    case PLAYER_ANIM_SPIN_R:
        return g->player.submerged ? row :
               mm_has(&g->progress, MM_ITEM_SCREW_ATTACK) ? PLAYER_ANIM_SCREW_ATTACK_R + side :
               mm_has(&g->progress, MM_ITEM_SPACE_JUMP) ? PLAYER_ANIM_SPACE_JUMP_R + side : row;
    default: return row;
    }
}

/* Walking rows share the leg cycle: switching between them keeps the frame. */
static bool walk_row(u16 row)
{
    row &= ~1;
    return row == PLAYER_ANIM_WALK_R || row == PLAYER_ANIM_WALK_SHOOT_R ||
           row == PLAYER_ANIM_WALK_AIM_UP_R || row == PLAYER_ANIM_WALK_AIM_DOWN_R;
}

/* The spin rows: one strip per facing, whose first frame only opens the spin. */
static bool spin_row(u16 row)
{
    row &= ~1;
    return row == PLAYER_ANIM_SPIN_R || row == PLAYER_ANIM_SPACE_JUMP_R || row == PLAYER_ANIM_SCREW_ATTACK_R;
}

/* Ticks of a drawing of the plain spin, as measured in the original (walk_spin): 4, then 3 and 2 in turns, a whole
   turn in 20. The other spins change every tick, but for the drawing that opens them. */
static s16 spin_frame_ticks(u16 row, u16 frame)
{
    if (!frame) return 4;
    return (row & ~1) != PLAYER_ANIM_SPIN_R ? 1 : frame & 1 ? 3 : 2;
}

/* Source order of every shot strip: up-left, up, up-right, left, right, down-left, down, down-right. */
static int shot_direction(const MmBeam *beam)
{
    return beam->vy < 0 ? (beam->vx < 0 ? 0 : beam->vx > 0 ? 2 : 1) :
           beam->vy > 0 ? (beam->vx < 0 ? 5 : beam->vx > 0 ? 7 : 6) :
           beam->vx < 0 ? 3 : 4;
}

/* PAL3 is shared by all shots. Beams use the beam sheet; missiles and supers use the missile
   sheet, whose palette replaces the beam's until the last shot and impact are gone. The
   selector only changes weapon when no shot is on screen, so the two never overlap. */
static inline __attribute__((always_inline)) const u16 *shot_colors(const Game *g)
{
    int i;
    for (i = 0; i < MM_BEAM_COUNT; ++i) {
        const MmBeam *beam = &g->weapon.beams[i];
        if ((beam->active || beam->impact_ticks) && beam->kind != MM_SHOT_BEAM) return missile_sprite.palette->data;
    }
    return g->weapon.selected != MM_WEAPON_BEAM ? missile_sprite.palette->data :
           g->weapon.upgrades & MM_BEAM_ICE ? beam_ice_sprite.palette->data :
           g->weapon.upgrades & MM_BEAM_WAVE ? pal_beam_wave.data : beam_sprite.palette->data;
}

/* Ticks after a hit in which Samus flashes white, every other tick. */
#define HURT_FLASH_TICKS 7

/* A full charge runs through these, one a tick. */
#define GLOW_STEPS 6
static const Palette *const power_glow[GLOW_STEPS] = {
    &pal_samus_power_white_0, &pal_samus_power_white_1, &pal_samus_power_white_2,
    &pal_samus_power_white_3, &pal_samus_power_white_4, &pal_samus_power_white_5
};
static const Palette *const varia_glow[GLOW_STEPS] = {
    &pal_samus_varia_white_0, &pal_samus_varia_white_1, &pal_samus_varia_white_2,
    &pal_samus_varia_white_3, &pal_samus_varia_white_4, &pal_samus_varia_white_5
};

/* PAL2: the suit she wears, replaced for a tick at a time by the original glow palettes. */
static bool screw_attacking(const Game *g)
{
    return g->player.spin_jumping && !g->player.stun && !g->player.submerged && mm_has(&g->progress, MM_ITEM_SCREW_ATTACK);
}

static const Palette *const power_screw[3] = {&pal_samus_power_green_0, &pal_samus_power_green_1, &pal_samus_power_green_2};
static const Palette *const varia_screw[3] = {&pal_samus_varia_green_0, &pal_samus_varia_green_1, &pal_samus_varia_green_2};

static const u16 *suit_colors(const Game *g)
{
    bool varia = mm_has(&g->progress, MM_ITEM_VARIA);
    if (g->health.invulnerable > MM_HIT_INVULNERABLE_TICKS - HURT_FLASH_TICKS && (g->health.invulnerable & 1))
        return varia ? pal_samus_varia_white_5.data : pal_samus_power_white_5.data;
    if (screw_attacking(g)) return (varia ? varia_screw : power_screw)[g->screw_step]->data;
    if (g->weapon.charge >= MM_CHARGE_TICKS) return (varia ? varia_glow : power_glow)[modu(g->frame, GLOW_STEPS)]->data;
    return varia ? pal_samus_varia_suit.data : pal_samus_power_suit.data;
}

static u16 lit_color(u16 color, u16 red, u16 green)
{
    u16 r = (color & 0xE) + (red << 1), g = (color & 0xE0) + (green << 5);
    return (color & 0xE00) | (g > 0xE0 ? 0xE0 : g) | (r > 0xE ? 0xE : r);
}

static void sync_suit_palette(Game *g)
{
    if (++g->screw_step >= 3) g->screw_step = 0;
    const u16 *colors = suit_colors(g);
    if (colors == g->suit_colors) return;
    g->suit_colors = colors;
    PAL_setPalette(PAL2, colors, DMA_QUEUE);
}

/* The Bomb Torizo turns white all over, on the ticks its flash is odd. PAL0 has the room and the status bar, so it borrows
   the palette of the shots for them: a shot in the air sparkles too. */
static const u16 all_white[16] = {0xEEE, 0xEEE, 0xEEE, 0xEEE, 0xEEE, 0xEEE, 0xEEE, 0xEEE, 0xEEE, 0xEEE, 0xEEE, 0xEEE, 0xEEE, 0xEEE, 0xEEE, 0xEEE};
static bool torizo_white(const Game *g)
{
    return (g->torizo.flash & 1) && (g->torizo.state == MM_TORIZO_FIGHTING || g->torizo.state == MM_TORIZO_EXPLODING);
}

static void sync_shot_palette(Game *g)
{
    const u16 *colors = torizo_white(g) ? all_white : shot_colors(g);
    if (colors == g->shot_colors) return;
    g->shot_colors = colors;
    PAL_setPalette(PAL3, colors, DMA_QUEUE);
}

/* The bar uses reserved duplicate/unused terrain colors (PAL0) in both built rooms.
   High priority puts it over the sprites, as in the original; the sprites stay low so they still
   draw over both (low priority) room planes. */
static u16 hud_attr(const Game *g, u16 cell)
{
    return TILE_ATTR_FULL(cell == MM_HUD_MAP_HERE ? PAL1 : PAL0, TRUE, FALSE, FALSE, g->hud_tile + cell);
}

static bool map_cell(u16 x, u16 y)
{
    return x >= MM_HUD_MAP_COLUMN && x < MM_HUD_MAP_COLUMN + MM_MINIMAP_COLUMNS &&
           y >= MM_HUD_MAP_ROW && y < MM_HUD_MAP_ROW + MM_MINIMAP_ROWS;
}

/* CPU writes to the VDP must not be interrupted by VBlank scroll/DMA commands. */
static void put_hud_cell(Game *g, u16 x, u16 y, u8 cell)
{
    SYS_disableInts();
    VDP_setTileMapXY(WINDOW, hud_attr(g, cell), x, y);
    SYS_enableInts();
    g->hud_cells[y][x] = cell;
}

/* Rows 0-3 follow energy, ammo and the selected weapon; only changed cells are written. */
static void draw_hud(Game *g, bool all)
{
    u8 cells[MM_HUD_ICON_ROWS][MM_HUD_COLUMNS];
    MmHudState state = {g->health.energy, g->health.energy_max, g->weapon.missiles, g->weapon.missiles_max,
                        g->weapon.supers, g->weapon.supers_max, g->weapon.selected};
    u16 x, y;
    if (MM_DEBUG_OVERLAY) return; /* The overlay uses these rows. */
    /* Building the cells costs about a tenth of a frame (digit divisions in software on the 68000),
       and the bar changes only with energy, ammo or the selected weapon. */
    if (!all && mm_hud_state_equal(&state, &g->hud_state)) return;
    g->hud_state = state;
    mm_hud_cells(&state, cells);
    for (y = 0; y < MM_HUD_ICON_ROWS; ++y)
        for (x = 0; x < MM_HUD_COLUMNS; ++x)
            if ((all || cells[y][x] != g->hud_cells[y][x]) && !map_cell(x, y)) put_hud_cell(g, x, y, cells[y][x]);
}

/* The original blinks the cell Samus is in from pink with white walls to orange with red ones. PAL0 has no such
   colors, so the lit cell is a tile of its own in PAL1, whose yellow and dark red are the same in every room. */
#define MAP_LIT 15
#define MAP_LIT_WALL 12
static void light_cell(const Game *g, u8 cell)
{
    const u32 *from = &hud_tiles.tiles[cell * 8];
    u16 i;
    SYS_disableInts();
    VDP_setAutoInc(2);
    *(vu32 *)VDP_CTRL_PORT = VDP_WRITE_VRAM_ADDR((u32)(g->hud_tile + MM_HUD_MAP_HERE) * 32);
    for (i = 0; i < 8; ++i) { /* Pixels are 4, the room, or 3, a wall; the lit ones of each kind, all at once. */
        u32 room = (from[i] >> 2) & 0x11111111, wall = (from[i] >> 1) & 0x11111111;
        *(vu32 *)VDP_DATA_PORT = (room << 4) - room + (wall << 3) + (wall << 2) + (0x11111111 - room - wall);
    }
    SYS_enableInts();
}

/* The mini-map: the explored screens around Samus, with hers blinking. Redrawn when she changes screen. */
#define MAP_BLINK_BIT 8
bool game_map_revealed(const Game *g)
{
    return g->area == MM_MAP_CRATERIA && (g->progress.abilities & MM_CRATERIA_MAP);
}

static void draw_map(Game *g, bool all)
{
    const unsigned char (*walls)[MM_MAP_COLUMNS] = world_map_walls[g->area];
    u8 cells[MM_MINIMAP_ROWS][MM_MINIMAP_COLUMNS];
    int column, row;
    u16 x, y;
    u8 here;
    bool blink = (g->frame & MAP_BLINK_BIT) != 0;
    if (MM_DEBUG_OVERLAY || !g->map_node) return;
    mm_map_cell(g->map_node, mm_pixel(g->player.x) + 20, mm_pixel(g->player.y) + 28, &column, &row);
    if (!all && column == g->map_column && row == g->map_row && blink == g->map_blink) return;
    here = MM_HUD_MAP_ROOM + (walls[row][column] == MM_MAP_NONE ? MM_MAP_INTERIOR : walls[row][column]);
    if (all || column != g->map_column || row != g->map_row) {
        light_cell(g, here);
        mm_map_explore(g->explored[g->area], column, row);
        mm_minimap(walls, g->explored[g->area], game_map_revealed(g), column, row, cells);
        for (y = 0; y < MM_MINIMAP_ROWS; ++y)
            for (x = 0; x < MM_MINIMAP_COLUMNS; ++x)
                if (all || cells[y][x] != g->hud_cells[MM_HUD_MAP_ROW + y][MM_HUD_MAP_COLUMN + x])
                    put_hud_cell(g, MM_HUD_MAP_COLUMN + x, MM_HUD_MAP_ROW + y, cells[y][x]);
    }
    g->map_column = column; g->map_row = row; g->map_blink = blink;
    put_hud_cell(g, MM_HUD_MAP_COLUMN + MM_MINIMAP_COLUMNS / 2, MM_HUD_MAP_ROW + MM_MINIMAP_ROWS / 2,
                 blink ? MM_HUD_MAP_HERE : here);
}

/* The message row under the bar: blank status bar tiles, then the text in the opaque font. */
static void draw_message(Game *g, const char *text)
{
    SYS_disableInts();
    VDP_fillTileMapRect(WINDOW, hud_attr(g, MM_HUD_BLANK), 0, MM_HUD_MESSAGE_ROW, MM_HUD_COLUMNS, 1);
    if (text) VDP_drawText(text, 1, MM_HUD_MESSAGE_ROW);
    VDP_setWindowVPos(FALSE, text ? MM_HUD_MESSAGE_ROW + 1 : MM_HUD_ROWS);
    SYS_enableInts();
}

/* Art and animation for each enemy kind; NULL keeps the simulated enemy invisible. A crawler has a
   second strip, drawn for a wall on its right. */
typedef struct {
    const SpriteDefinition *definition, *wall;
    u16 frame_count, frame_ticks;
    s16 draw_x, draw_y, wall_x, wall_y;
} EnemyArt;

static const EnemyArt enemy_art[MM_ENEMY_KIND_COUNT] = {
    {NULL, NULL, 0, 0, 0, 0, 0, 0},
    {&zoomer_sprite, &zoomer_wall_sprite, ZOOMER_FRAME_COUNT, ZOOMER_FRAME_TICKS,
     ZOOMER_DRAW_X, ZOOMER_DRAW_Y, ZOOMER_DRAW_X, ZOOMER_DRAW_Y},
    {&skree_sprite, NULL, SKREE_FRAME_COUNT, SKREE_FRAME_TICKS, SKREE_DRAW_X, SKREE_DRAW_Y, 0, 0},
    {&ripper_sprite, NULL, RIPPER_FRAME_COUNT, 0, RIPPER_DRAW_X, RIPPER_DRAW_Y, 0, 0},
    {&alcoon_sprite, NULL, ALCOON_FRAME_COUNT, 0, ALCOON_DRAW_X, ALCOON_DRAW_Y, 0, 0},
    {&waver_sprite, NULL, WAVER_FRAME_COUNT, 0, WAVER_DRAW_X, WAVER_DRAW_Y, 0, 0},
    {&maw_sprite, NULL, MAW_FRAME_COUNT, 0, MAW_DRAW, MAW_DRAW, 0, 0},
    {&mellow_sprite, NULL, 4, MELLOW_FRAME_TICKS, MELLOW_DRAW_X, MELLOW_DRAW_Y, 0, 0},
    {&rio_sprite, NULL, 0, 0, RIO_DRAW_X, RIO_DRAW_Y, 0, 0},
    {&sciser_sprite, &sciser_wall_sprite, SCISER_FRAME_COUNT, SCISER_FRAME_TICKS,
     SCISER_DRAW, SCISER_DRAW, SCISER_DRAW, SCISER_DRAW},
    {&kihunter_sprite, NULL, 0, 0, KIHUNTER_DRAW_X, KIHUNTER_DRAW_Y, 0, 0},
    {&zebbo_sprite, NULL, 0, 0, 0, 0, 0, 0}
};

/* Frames of the Kihunter's sheet, from the original's instruction lists. */
static u16 kihunter_frame(const MmEnemy *enemy)
{
    static const u8 fly[5] = {0, 0, 1, 1, 2};
    static const u8 swoop[46] = {3, 3, 4, 4, 4, 4, 4, 4, 3, 3, 5, 5, 6, 6, 7, 7, 7, 7, 7, 7, 7, 7, 7,
                                 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7};
    u16 age = enemy->age, t = enemy->timer;
    switch (enemy->state) {
    case MM_KIHUNTER_SWOOP:
        if (age >= 8 && age < 8 + 46) return swoop[age - 8];
        break;
    case MM_KIHUNTER_FALL:
    case MM_KIHUNTER_HOP:
        return 8;
    case MM_KIHUNTER_CROUCH:
        return t < 8 ? 8 : t < 16 ? 9 : t < 27 ? 10 : t < 29 ? 9 : 8;
    case MM_KIHUNTER_LAND:
        return t < 8 ? 8 : t < 16 ? 9 : t < 27 ? 10 : t < 35 ? 9 : 8;
    case MM_KIHUNTER_SPIT:
        return t < 32 ? 11 : t < 38 ? 12 : t < 54 ? 13 : t < MM_KIHUNTER_SPIT_AT ? 14 : 15;
    default:
        break;
    }
    return fly[modu(age, 5)];
}

static u16 enemy_frame(const MmEnemy *enemy, const EnemyArt *art)
{
    u16 age = enemy->age;
    if (enemy->kind == MM_ENEMY_ZEBBO) {
        static const u8 rise[] = {0, 0, 1, 2, 2, 1}, fly[] = {3, 4, 5, 4};
        return enemy->state == MM_ENEMY_STATE_ATTACK ? fly[modu(age, 12) / 3] : rise[modu(age, 6)];
    }
    if (enemy->kind == MM_ENEMY_SKREE) {
        static const u8 hang[4] = {0, 2, 3, 4}, dive[4] = {2, 3, 4, 0};
        if (enemy->state == MM_ENEMY_STATE_IDLE) return hang[(age / SKREE_FRAME_TICKS) & 3];
        if (enemy->state == MM_ENEMY_STATE_PREPARE) return enemy->timer <= 8;
        return dive[(age / SKREE_ATTACK_FRAME_TICKS) & 3];
    }
    if (enemy->kind == MM_ENEMY_RIPPER) {
        age = modu(age, RIPPER_LOOP_TICKS);
        return age < 8 ? 0 : age < 15 ? 1 : age < 23 ? 0 : 2;
    }
    if (enemy->kind == MM_ENEMY_WAVER) {
        static const u8 spin[4] = {3, 4, 0, 1};
        return enemy->timer ? spin[divu(MM_WAVER_SPIN_TICKS - enemy->timer, WAVER_SPIN_FRAME_TICKS)] : 2;
    }
    if (enemy->kind == MM_ENEMY_MAW) {
        static const u8 view[8] = {0, 3, 6, 3, 0, 3, 6, 3};
        return view[enemy->back] + (age < 5 ? 0 : age < 8 || age >= 88 ? 1 : 2);
    }
    if (enemy->kind == MM_ENEMY_KIHUNTER) return kihunter_frame(enemy);
    if (enemy->kind == MM_ENEMY_RIO) { /* Waiting, diving (and then flapping) and landing on the ceiling. */
        static const u8 wait[12] = {0, 1, 0, 1, 0, 1, 0, 1, 2, 3, 2, 3};
        if (enemy->state == MM_RIO_WAIT) return wait[modu(age >> 2, 12)];
        if (enemy->state == MM_RIO_LAND) return 6 - divu(age, 3);
        if (enemy->state == MM_RIO_SWOOP && age < 15) return 2 + divu(age, 3);
        return divu(age, 3) & 1 ? 6 : 7;
    }
    if (enemy->kind == MM_ENEMY_SCISER) {
        static const u8 step[4] = {0, 1, 2, 1};
        return step[divu(age, SCISER_FRAME_TICKS) & 3];
    }
    if (enemy->kind == MM_ENEMY_ALCOON) {
        u16 t = enemy->timer, shot = divu(t, MM_ALCOON_SHOT_TICKS);
        if (enemy->state == MM_ALCOON_RISE) return 8;
        if (enemy->state == MM_ALCOON_WALK) return divu(t, MM_ALCOON_STEP_TICKS);
        if (enemy->state != MM_ALCOON_SPIT) return 3;
        /* Just spat for 10 ticks (40 the last time), wing back, mouth opening, about to spit, closing. */
        t -= shot * MM_ALCOON_SHOT_TICKS;
        if (shot == 3 || (shot && t < 10)) return 7;
        return t < 20 ? 4 : t < 29 ? 5 : t < 45 ? 6 : 5;
    }
    return modu(divu(age, art->frame_ticks), art->frame_count);
}

/* The chain between a maw's base, 8 px into the wall, and its head; it shows with the head. */
static void render_maw(Game *g, const MmEnemy *enemy, Sprite **parts, const Sprite *head, bool *added)
{
    u16 i, palette;
    s16 home_x, home_y;
    if (!head && !parts[0]) return;
    home_x = mm_pixel(enemy->home_x) + 8 - g->camera.x; home_y = mm_pixel(enemy->home_y) + 8 - g->camera.y;
    palette = head ? head->attribut >> 13 & 3 : 0;
    for (i = 0; i < MAW_PARTS; ++i) {
        s16 x = home_x, y = home_y;
        if (!head) {
            if (parts[i]) SPR_releaseSprite(parts[i]);
            parts[i] = NULL;
            continue;
        }
        if (!parts[i]) {
            if (*added) continue;
            *added = TRUE;
            parts[i] = SPR_addSprite(&maw_body_sprite, 0, 0, TILE_ATTR(PAL1, FALSE, enemy->facing_left, FALSE));
            if (!parts[i]) continue;
            SPR_setDepth(parts[i], SPR_MAX_DEPTH - 2);
            SPR_setAutoAnimation(parts[i], FALSE);
        }
        if (i < MM_MAW_SEGMENTS) { x += enemy->joints[i][0]; y += enemy->joints[i][1]; }
        else y += enemy->facing_left ? 8 : -8;
        SPR_setPalette(parts[i], palette);
        SPR_setPosition(parts[i], x, y);
    }
}

static void render_maws(Game *g, bool *added)
{
    u16 i, maw = 0;
    for (i = 0; i < g->enemies.count && maw < MAW_ROOM_MAX; ++i)
        if (g->enemies.enemies[i].kind == MM_ENEMY_MAW)
            render_maw(g, &g->enemies.enemies[i], &g->maw_sprites[maw++ * MAW_PARTS], g->enemy_sprites[i], added);
}

/* Behind their Kihunter, or falling on their own once it lost them. */
static void render_wings(Game *g)
{
    static const u8 beat[5] = {0, 0, 1, 1, 2};
    u16 i, pair = 0;
    for (i = 0; i < g->enemies.count && pair < KIHUNTER_ROOM_MAX; ++i) {
        const MmEnemy *enemy = &g->enemies.enemies[i];
        const SpriteDefinition *definition = enemy->holding ? &kihunter_wings_loose_sprite : &kihunter_wings_sprite;
        Sprite **slot;
        int x, y;
        if (enemy->kind != MM_ENEMY_KIHUNTER) continue;
        slot = &g->wing_sprites[pair++];
        x = mm_pixel(enemy->holding ? enemy->home_x : enemy->x) - g->camera.x - (enemy->holding ? KIHUNTER_LOOSE_DRAW_X : KIHUNTER_WINGS_DRAW_X);
        y = mm_pixel(enemy->holding ? enemy->home_y : enemy->y) - g->camera.y - (enemy->holding ? KIHUNTER_LOOSE_DRAW_Y : KIHUNTER_WINGS_DRAW_Y);
        if (!enemy->active || (enemy->holding ? !enemy->rest : !g->enemy_sprites[i]) ||
            x <= -48 || x >= VIEW_WIDTH || y <= -32 || y >= VIEW_HEIGHT) {
            if (*slot) { SPR_releaseSprite(*slot); *slot = NULL; }
            continue;
        }
        if (!*slot) {
            *slot = SPR_addSprite(definition, 0, 0, TILE_ATTR(PAL1, FALSE, FALSE, FALSE));
            if (!*slot) continue;
            SPR_setDepth(*slot, SPR_MAX_DEPTH - 2);
            SPR_setAutoAnimation(*slot, FALSE);
        }
        if ((*slot)->definition != definition) SPR_setDefinition(*slot, definition);
        SPR_setHFlip(*slot, !enemy->holding && !enemy->facing_left);
        SPR_setFrame(*slot, enemy->holding ? 0 : beat[modu(enemy->age, 5)]);
        SPR_setPosition(*slot, x, y);
    }
}

/* The engine's call costs a sixth of a line even when the sprite is already hidden, and most of them are. */
static inline void hide(Sprite *sprite)
{
    if (sprite->visibility || (sprite->status & SPR_FLAG_AUTO_VISIBILITY)) SPR_setVisibility(sprite, HIDDEN);
}

/* Fuses blink faster near the end; a blast plays its five frames once. */
static void render_bombs(Game *g)
{
    int i;
    for (i = 0; i < MM_BOMB_MAX; ++i) {
        const MmBomb *bomb = &g->bombs.bombs[i];
        Sprite *sprite = g->bomb_sprites[i];
        const SpriteDefinition *definition = bomb->blast ? &bomb_blast_sprite : &bomb_definition;
        int half = bomb->blast ? 16 : 4;
        if (!bomb->fuse && !bomb->blast) { hide(sprite); continue; }
        if (sprite->definition != definition) SPR_setDefinition(sprite, definition);
        SPR_setVisibility(sprite, AUTO_FAST);
        SPR_setAutoAnimation(sprite, FALSE);
        SPR_setFrame(sprite, bomb->blast ? (MM_BOMB_BLAST_TICKS - bomb->blast) / MM_BOMB_FRAME_TICKS :
                             (bomb->fuse >> (bomb->fuse > 15 ? 2 : 1)) & 3);
        SPR_setPosition(sprite, bomb->x - g->camera.x - half, bomb->y - g->camera.y - half);
    }
}

/* Whether art up to 64 px wide and tall at this room position can show. What cannot is hidden and skipped:
   the sprite engine charges for every frame change and position, seen or not. */
static bool on_screen(const Game *g, int x, int y)
{
    x -= g->camera.x; y -= g->camera.y;
    return x > -64 && x < VIEW_WIDTH && y > -64 && y < VIEW_HEIGHT;
}

/* A sprite that lives only while its thing is on screen: there are tiles for few of them. Returns NULL when it
   is not, or when no tiles are left; it then shows up as soon as something gives them back. */
static Sprite *passing_sprite(Sprite **slot, const SpriteDefinition *definition, bool shown, u16 depth)
{
    if (*slot && (!shown || (*slot)->definition != definition)) { SPR_releaseSprite(*slot); *slot = NULL; }
    if (!shown) return NULL;
    if (!*slot) {
        *slot = SPR_addSprite(definition, 0, 0, TILE_ATTR(PAL2, FALSE, FALSE, FALSE));
        if (*slot) { SPR_setDepth(*slot, depth); SPR_setAutoAnimation(*slot, FALSE); }
    }
    return *slot;
}

/* Her feet sink 2 px into it. Two drawings take turns, on the way and at rest. */
#define PLATFORM_HALF 16
#define PLATFORM_FRAME_BIT 2
#define PLATFORM_COLOR 8 /* Of PAL1: brown in the first drawing, the lilac of the lights in the second. */
static void render_platform(Game *g)
{
    static u16 color; /* Until the VBlank. */
    s16 x, y, frame = (g->frame & PLATFORM_FRAME_BIT) != 0;
    if (!g->platform_sprite) return;
    x = g->room->elevator->x - PLATFORM_HALF; y = mm_pixel(g->platform_y) - 2;
    if (!on_screen(g, x, y)) { hide(g->platform_sprite); return; }
    SPR_setVisibility(g->platform_sprite, AUTO_FAST);
    if (frame != g->platform_sprite->frameInd && !PAL_isDoingFade()) {
        color = frame ? 0xECC : g->room->palette_bg->data[PLATFORM_COLOR];
        PAL_setColors(16 + PLATFORM_COLOR, &color, 1, DMA_QUEUE);
    }
    SPR_setFrame(g->platform_sprite, frame);
    SPR_setPosition(g->platform_sprite, x - g->camera.x, y - g->camera.y);
}

static void render_drops(Game *g)
{
    /* Row, drawings and ticks of each, per MM_DROP_*. The drawings on PAL0 are bits of room. */
    static const struct { u8 row, frames, ticks, room; } looks[MM_DROP_KIND_COUNT] = {
        [MM_DROP_ENERGY] = {0, 4, 8, 15}, [MM_DROP_BIG_ENERGY] = {1, 4, 8, 15}, [MM_DROP_MISSILE] = {2, 4, 6, 0}, [MM_DROP_SUPER] = {3, 2, 5, 0}
    };
    u16 i, frame;
    if (!g->drops_shown && !g->drops.live) return;
    g->drops_shown = g->drops.live; /* One frame more, to give the sprites back. */
    for (i = 0; i < MM_DROP_MAX; ++i) {
        const MmDrop *drop = &g->drops.drops[i];
        Sprite *sprite;
        if (!drop->active && !g->drop_sprites[i]) continue;
        sprite = passing_sprite(&g->drop_sprites[i], &drop_sprite, drop->active && on_screen(g, drop->x, drop->y), SPR_MAX_DEPTH - 3);
        if (!sprite) continue;
        frame = modu(divu(MM_DROP_LIFE_TICKS - drop->life, looks[drop->kind].ticks), looks[drop->kind].frames);
        SPR_setAnimAndFrame(sprite, looks[drop->kind].row, frame);
        SPR_setPalette(sprite, looks[drop->kind].room >> frame & 1 ? PAL0 : PAL2);
        SPR_setPosition(sprite, drop->x - g->camera.x - 8, drop->y - g->camera.y - 8);
    }
}

/* Drawings of each effect and where its point is in their cell; none for the one that only spawns others. */
typedef struct { const SpriteDefinition *definition; s16 x, y; } EffectArt;
static const EffectArt effect_art[] = {
    [MM_EFFECT_SMOKE] = {&smoke_sprite, 4, 4}, [MM_EFFECT_EXPLOSION] = {&explosion_sprite, 16, 16},
    [MM_EFFECT_SUPER_EXPLOSION] = {&super_explosion_sprite, 24, 24}, [MM_EFFECT_SPLASH] = {&splash_sprite, 16, 24},
    [MM_EFFECT_STEP] = {&step_splash_sprite, 4, 4}, [MM_EFFECT_BUBBLES] = {&bubbles_sprite, 8, 24},
    [MM_EFFECT_DUST] = {&smoke_sprite, 4, 4},
    [MM_EFFECT_DEATH] = {&explosion_sprite, 16, 16}, [MM_EFFECT_BIG_DEATH] = {NULL, 0, 0}
};

static void render_effects(Game *g)
{
    u16 i;
    if (!g->effects_shown && !g->effects.live) return;
    g->effects_shown = g->effects.live;
    for (i = 0; i < MM_EFFECT_MAX; ++i) {
        const MmEffect *effect = &g->effects.effects[i];
        const EffectArt *art = &effect_art[effect->kind];
        Sprite *sprite;
        s16 frame;
        if (effect->kind == MM_EFFECT_NONE && !g->effect_sprites[i]) continue;
        sprite = passing_sprite(&g->effect_sprites[i], art->definition, art->definition && effect->age >= 0 &&
                                on_screen(g, effect->x, effect->y), SPR_MAX_DEPTH - 3);
        if (!sprite) continue;
        if (effect->kind == MM_EFFECT_SPLASH || effect->kind == MM_EFFECT_BUBBLES)
            SPR_setPalette(sprite, PAL1);
        frame = mm_effect_frame(effect);
        SPR_setFrame(sprite, frame);
        SPR_setPosition(sprite, effect->x - g->camera.x - art->x,
                        effect->y - g->camera.y - art->y - (effect->kind == MM_EFFECT_DUST ? frame << 2 : 0));
    }
}

/* The Bomb Torizo. Its tiles stay in VRAM, at the end of the ones of the room, and its drawings are lists of up to 40
   hardware sprites that follow the ones of the engine: Samus, her shots and the explosions are in front of it. */
#define TORIZO_ROOM ROOM_CRATERIA_15
#define TORIZO_SEAL_TICKS 40 /* From the bombs to the door. */
#define SCREEN_SPRITES 64
static u16 torizo_tile;

static bool torizo_room(const Game *g) { return g->room_index == TORIZO_ROOM; }

typedef struct { VDPSprite *next; u16 count, base; } SpriteList;

static void add_pieces(SpriteList *list, const MmTorizoPiece *piece, u16 count, s16 x, s16 y, bool mirrored)
{
    VDPSprite *sprite = list->next;
    u16 index = list->count, base = list->base;
    if (index + count > SCREEN_SPRITES) count = SCREEN_SPRITES - index;
    x += 0x80; y += 0x80;
    while (count--) {
        u16 tile = piece->tile, width = 8;
        sprite->y = y + piece->y;
        sprite->size = SPRITE_SIZE(1, 1);
        if (tile & 0x8000) { sprite->size = SPRITE_SIZE(2, 2); width = 16; tile &= 0x7FFF; }
        sprite->link = ++index;
        tile += base;
        if (mirrored) { sprite->attribut = tile ^ TILE_ATTR_HFLIP_MASK; sprite->x = x - piece->x - width; }
        else { sprite->attribut = tile; sprite->x = x + piece->x; }
        ++sprite; ++piece;
    }
    list->next = sprite;
    list->count = index;
}

static void render_torizo(Game *g)
{
    const MmTorizo *t = &g->torizo;
    SpriteList list = {vdpSpriteCache, 0, 0};
    u16 i, first;
    if (t->state <= MM_TORIZO_STATUE || t->state >= MM_TORIZO_GONE) return;
    while (list.next->link) { ++list.next; ++list.count; } /* The engine writes its entries in order. */
    first = ++list.count;
    ++list.next;
    list.base = TILE_ATTR_FULL(PAL2, FALSE, FALSE, FALSE, torizo_tile);
    if (t->flying) for (i = 0; i < MM_TORIZO_SHOT_MAX; ++i) {
        const MmTorizoShot *shot = &t->shots[i];
        s16 look;
        if (!shot->kind) continue;
        look = mm_torizo_look(shot);
        if (look < 0) continue;
        add_pieces(&list, &mm_torizo_look_pieces[mm_torizo_looks[look].first], mm_torizo_looks[look].count,
                   mm_pixel(shot->x) - g->camera.x, mm_pixel(shot->y) - g->camera.y, shot->vx > 0);
    }
    if (t->dripping) for (i = 0; i < MM_TORIZO_DRIP_MAX; ++i) {
        const MmTorizoDrip *drip = &t->drips[i];
        MmTorizoPiece piece = {-4, -4, MM_TORIZO_DRIP_TILE};
        if (!drip->age) continue;
        piece.tile += mm_torizo_drip_look(drip);
        add_pieces(&list, &piece, 1, mm_pixel(drip->x) - g->camera.x, mm_pixel(drip->y) - g->camera.y, FALSE);
    }
    list.base = TILE_ATTR_FULL(torizo_white(g) ? PAL3 : PAL0, FALSE, FALSE, FALSE, torizo_tile);
    if (t->state <= MM_TORIZO_EYE) for (i = 0; i < MM_TORIZO_STONES; ++i) {
        MmTorizoPiece piece = {0, 0, 0x8000 | (MM_TORIZO_RUBBLE_TILE + i * 4)};
        s16 x, y;
        if (mm_torizo_stone(t, i, &x, &y)) add_pieces(&list, &piece, 1, x - g->camera.x, y - g->camera.y, FALSE);
    }
    if (mm_torizo_shown(t)) {
        const MmTorizoFrame *frame = &mm_torizo_frames[t->frame];
        const MmTorizoPart *part = &mm_torizo_parts[frame->first];
        s16 x = mm_pixel(t->x) - g->camera.x, y = mm_pixel(t->y) - g->camera.y;
        bool mirrored = !t->facing_left;
        for (i = frame->count; i > 0; --i, ++part) {
            const MmTorizoSpan *span = &mm_torizo_components[part->component];
            add_pieces(&list, &mm_torizo_pieces[span->first], span->count, mirrored ? x - part->x : x + part->x, y + part->y, mirrored);
        }
    }
    if (list.count == first) return;
    vdpSpriteCache[first - 1].link = first;
    list.next[-1].link = 0;
    DMA_queueDmaFast(DMA_VRAM, &vdpSpriteCache[first], VDP_SPRITE_TABLE + first * sizeof(VDPSprite),
                     (list.count - first) * sizeof(VDPSprite) / 2, 2);
}

/* Its colors are four entries of PAL0; the black of its end is only there, as the rest belong to
   the room. The door turns grey while it is locked, and blinks once it is not. */
#define TORIZO_BLACK 0x100
#define DOOR_COLOR 9
#define DOOR_COLORS 3
static void sync_torizo_colors(Game *g)
{
    static u16 body[MM_TORIZO_FREE_COLORS], door[DOOR_COLORS]; /* Until the VBlank. */
    const MmTorizo *t = &g->torizo;
    u16 i, look, grey;
    if (t->state == MM_TORIZO_ABSENT) return;
    look = t->state == MM_TORIZO_BLINKING ? TORIZO_BLACK : t->fade;
    if (look != g->torizo_colors && t->state < MM_TORIZO_GONE) {
        g->torizo_colors = look;
        for (i = 0; i < MM_TORIZO_FREE_COLORS; ++i) {
            body[i] = look == TORIZO_BLACK ? 0 : mm_torizo_fade[look][i];
            PAL_setColors(mm_torizo_slots[i], &body[i], 1, DMA_QUEUE);
        }
    }
    grey = g->sealed || (g->unsealed && g->door_locks[0].state == MM_DOOR_CLOSED && (g->frame & 8));
    if (grey == g->door_colors) return;
    g->door_colors = grey;
    for (i = 0; i < DOOR_COLORS; ++i) {
        u16 color = g->room->palette_bg->data[DOOR_COLOR + i], level;
        if (grey) {
            level = ((color & 0xE) + ((color >> 4 & 0xE) << 1) + (color >> 8 & 0xE)) >> 2 & 0xE;
            color = level << 8 | level << 4 | level;
        }
        door[i] = color;
    }
    PAL_setColors(16 + DOOR_COLOR, door, DOOR_COLORS, DMA_QUEUE);
}

/* The coloured doors, by their number in the save (docs/adr/0018): never reused nor reordered. */
static const struct { u8 room, door; } coloured_doors[] = {{ROOM_CRATERIA_14, 1}, {ROOM_BRINSTAR_2, 1}};
static u16 door_flag(u16 room, u16 door)
{
    u16 i;
    for (i = 0; i < sizeof(coloured_doors) / sizeof(coloured_doors[0]); ++i)
        if (coloured_doors[i].room == room && coloured_doors[i].door == door) return 1 << i;
    return 0;
}

/* The cap of a coloured door. In Brinstar 2 it shares the picture with a blue one, so it has entries of its own, that nothing
   else there uses. In Crateria 14 none is free, but the two doors are far apart: the entries of the blue change with the picture. */
#define LOCK_COLOR 6
static u16 lock_entry(const Game *g) { return 16 + (g->room_index == ROOM_BRINSTAR_2 ? LOCK_COLOR : DOOR_COLOR); }

static const u16 *lock_look(const Game *g)
{
    static const u16 looks[][DOOR_COLORS] = {[ROOM_DOOR_RED] = {0x20A, 0x82C, 0xEAE}, [ROOM_DOOR_GREEN] = {0x042, 0x2A4, 0x0E8}};
    u16 i;
    for (i = 0; i < g->door_lock_count; ++i) {
        const RoomDoorDef *door = &g->room->doors[i];
        if (g->lock_colors[i] == ROOM_DOOR_BLUE || mm_lock_flashes(&g->door_locks[i])) continue;
        if (lock_entry(g) == 16 + LOCK_COLOR || on_screen(g, door->position.x, door->position.y)) return looks[g->lock_colors[i]];
    }
    return &g->room->palette_bg->data[DOOR_COLOR];
}

static NO_INLINE void sync_lock_colors(Game *g)
{
    static u16 colors[DOOR_COLORS]; /* Until the VBlank. */
    const u16 *look;
    if (!g->lock_shown || PAL_isDoingFade() || (look = lock_look(g)) == g->lock_shown) return;
    g->lock_shown = look;
    memcpy(colors, look, sizeof colors);
    PAL_setColors(lock_entry(g), colors, DOOR_COLORS, DMA_QUEUE);
}

/* Its eye, its belly and its head change by tiles: one set a frame. */
static void sync_torizo_tiles(Game *g)
{
    u16 i, patch;
    if (!g->torizo.patches) return;
    for (patch = 0; !(g->torizo.patches >> patch & 1); ++patch);
    g->torizo.patches &= ~(1 << patch);
    for (i = 0; i < mm_torizo_patch_spans[patch].count; ++i) {
        const MmTorizoPatch *tile = &mm_torizo_patches[mm_torizo_patch_spans[patch].first + i];
        VDP_loadTileData((const u32 *)tile->pixels, torizo_tile + tile->tile, 1, DMA_QUEUE);
    }
}

/* The stone faces and the eye that look for Samus once she has the Morph Ball. Only the faces of the first room of Brinstar
   turn, so only there they are sprites; the others are drawn on the wall and get a glow over them. */
#define EYE_ROOM ROOM_BRINSTAR_1
#define EYE_X 1032
#define EYE_Y 584
/* Its light is the room itself in lit colors, drawn for each direction (scripts/build_watchers.py). */
#define BEAM_X 16
#define BEAM_Y 40
#define BEAM_WIDTH 256
#define BEAM_FIRST 40 /* One drawing per unit of mm_angle. */
#define BEAM_LAST 130
#define BEAM_TILES 153 /* Largest cover checked by build_watchers.py. */
#define LIT_FIRST 3 /* The entries of PAL1 from the first lit color to the last; some in between belong to the room. */
#define LIT_COUNT 12
static const struct { u16 room; s16 x, y, side; } faces[] = { /* Their centres; side: where they can turn, 0 if they cannot. */
    {ROOM_BRINSTAR_1, 1352, 576, 1}, {ROOM_BRINSTAR_1, 1464, 576, -1}, {ROOM_BRINSTAR_1, 1160, 696, -1}, {ROOM_BRINSTAR_1, 1064, 696, 1},
    {ROOM_BRINSTAR_2, 72, 136, 0}, {ROOM_BRINSTAR_2, 184, 136, 0}, {ROOM_BRINSTAR_2, 232, 278, 0},
    {ROOM_BRINSTAR_2, 232, 358, 0}, {ROOM_BRINSTAR_2, 24, 278, 0},
    {ROOM_CRATERIA_13, 256, 72, 0}, {ROOM_CRATERIA_13, 128, 72, 0}, {ROOM_CRATERIA_13, 384, 72, 0},
    {ROOM_CRATERIA_13, 128, 184, 0}, {ROOM_CRATERIA_13, 256, 184, 0}, {ROOM_CRATERIA_13, 384, 184, 0}
};

static void init_watchers(Game *g)
{
    u16 i;
    g->face_count = 0;
    for (i = 0; i < sizeof(faces) / sizeof(faces[0]); ++i) if (faces[i].room == g->room_index && g->face_count < MM_FACE_MAX)
        g->faces[g->face_count++] = (MmFace){faces[i].x, faces[i].y, faces[i].side, 0};
    mm_glow_init(&g->glow);
    mm_eye_init(&g->eye, EYE_X, EYE_Y);
}

static void tick_watchers(Game *g)
{
    s16 x, y;
    u16 i;
    if (!g->face_count || !mm_has(&g->progress, MM_ITEM_MORPH_BALL)) return;
    mm_glow_tick(&g->glow);
    if (g->room_index != EYE_ROOM) return;
    x = mm_pixel(g->player.x) + 20;
    y = mm_pixel(g->player.y) + ((g->player.hitbox.top + g->player.hitbox.bottom) >> 1);
    for (i = 0; i < g->face_count; ++i)
        if (mm_face_tick(&g->faces[i], x, y)) g->glow.ticks = MM_GLOW_TICKS;
    if (mm_eye_tick(&g->eye, x, y) < 0) g->sounds |= MM_SOUND_EYE_OFF;
}

/* One new sprite a frame, as each costs up to a tenth of it. */
static Sprite *watcher_sprite(Sprite **slot, const SpriteDefinition *definition, bool shown, u16 depth, bool *added)
{
    if (shown && !*slot) {
        if (*added) return NULL;
        *added = TRUE;
    }
    return passing_sprite(slot, definition, shown, depth);
}

/* scripts/build_watchers.py shares the cave strips and edge masks between directions. Each frame has a
   tile count and chunk size, the sprites that cover the cone and commands in VDP order. */
typedef struct {
    u32 rows, strips, rocks, masks, frames, edges;
    u16 offset[BEAM_LAST - BEAM_FIRST + 1];
} BeamData;
/* A side of the cone: a 16.16 line, four times its column, in the rows it crosses. The far arc in the others. */
typedef struct {
    s32 start, step;
    u8 first, count;
} BeamRay;
#define BEAM_ROWS 192
static u16 beam_edges[2][148 * 2]; /* Both sides in each row, of the drawing in each bank. */
static s32 beam_side[2];
static u16 beam_row;
/* The frame of each bank, put together as its drawing begins. No tileset: the upload is manual. */
typedef struct {
    AnimationFrame frame;
    FrameVDPSprite parts[16];
} BeamFrame;
static BeamFrame beam_covers[2];
static AnimationFrame *beam_frames[2] = {&beam_covers[0].frame, &beam_covers[1].frame};
static Animation beam_animation = {2, 0, beam_frames};
static Animation *beam_animations[] = {&beam_animation};
static const SpriteDefinition eye_beam_sprite = {BEAM_WIDTH, 192, NULL, 1, beam_animations, BEAM_TILES, 16};
static u16 beam_tile, beam_place, beam_sent, beam_count, beam_chunk, beam_scroll, beam_next_scroll;
static s16 beam_shown, beam_coming;
static const s16 *beam_command;

/* A plain cave tile needs only its position. Bit 14 adds a mask word (also set for negative
   rock offsets). -1 is a blank. A negative mask adds rock over the moving cave.
   Each nonzero clip is two offsets into the shared four-row masks. */
static NO_INLINE void draw_beam_tiles(u32 *out, u16 count)
{
    const BeamData *data = __builtin_assume_aligned(eye_beam_data, 2);
    const u8 *row = eye_beam_data + data->rows + (beam_next_scroll >> 3);
    const u8 *strips = eye_beam_data + data->strips + ((beam_next_scroll & 7) << 5);
    const u8 *rocks = eye_beam_data + data->rocks;
    const u8 *masks = eye_beam_data + data->masks;
    const s16 *cmd = beam_command;
    do {
        s16 pos = *cmd++, clip;
        const u32 *src, *rock = NULL;
        const u32 *mask;
        if (pos == -1) {
            out[0] = out[1] = out[2] = out[3] = out[4] = out[5] = out[6] = out[7] = 0;
            out += 8;
            continue;
        }
        src = (const u32 *)(pos < 0 ? rocks - pos : strips + ((u16)row[pos & 0x3FFF] << 8));
        clip = (pos & 0x4000) ? *cmd++ : 0;
        if (clip < 0) {
            rock = (const u32 *)(rocks + *cmd++);
            clip = ~clip;
        }
        if (rock) {
#define MIX(i) out[i] = (src[i] & rock[8+i]) | rock[i]
            MIX(0); MIX(1); MIX(2); MIX(3); MIX(4); MIX(5); MIX(6); MIX(7);
#undef MIX
            if (!clip) { out += 8; continue; }
            src = out;
        }
        if (clip) {
            mask = (const u32 *)(masks + clip);
            out[0] = src[0] & mask[0]; out[1] = src[1] & mask[1];
            out[2] = src[2] & mask[2]; out[3] = src[3] & mask[3];
            mask = (const u32 *)(masks + *cmd++);
            out[4] = src[4] & mask[0]; out[5] = src[5] & mask[1];
            out[6] = src[6] & mask[2]; out[7] = src[7] & mask[3];
        } else {
            out[0] = src[0]; out[1] = src[1]; out[2] = src[2]; out[3] = src[3];
            out[4] = src[4]; out[5] = src[5]; out[6] = src[6]; out[7] = src[7];
        }
        out += 8;
    } while (--count);
    beam_command = cmd;
}

/* The next rows of the sides of the cone, in the time left. TRUE when all are there. */
static NO_INLINE bool draw_beam_edges(const u8 *drawing, u16 rows)
{
    const BeamData *data = __builtin_assume_aligned(eye_beam_data, 2);
    const u16 *far = __builtin_assume_aligned(eye_beam_data + data->edges, 2);
    u16 first = drawing[0], end = drawing[1] + 1, side;
    if (beam_row >= end) return TRUE;
    if (end - beam_row > rows) end = beam_row + rows;
    for (side = 0; side < 2; ++side) {
        const BeamRay *ray = (const BeamRay *)(far + BEAM_ROWS) + beam_coming + side * 8;
        u16 *out = beam_edges[beam_place ^ 1] + (beam_row - first) * 2 + side;
        u16 y = beam_row, last = ray->first + ray->count;
        s32 x = beam_side[side], step = ray->step;
        if (last > end) last = end;
        for (; y < end && y < ray->first; ++y, out += 2) *out = far[y];
        if (y < last) {
            u16 left = last - y - 1;
            u32 t;
            y = last;
            __asm__ volatile (
                "1: move.l %1,%3\n swap %3\n and.w %5,%3\n move.w %3,(%0)\n addq.l #4,%0\n add.l %4,%1\n dbra %2,1b"
                : "+a"(out), "+d"(x), "+d"(left), "=&d"(t) : "d"(step), "d"((u16)~3) : "cc", "memory");
        }
        for (; y < end; ++y, out += 2) *out = far[y];
        beam_side[side] = x;
    }
    beam_row = end;
    return end > drawing[1];
}

/* Keep the current drawing until the other VRAM bank is complete. The cave scrolls at 3/4 of
   camera X, while camera Y is locked to 512 in this corridor. Freeze both angle and phase per drawing. */
static void stream_beam(const Game *g)
{
    u16 count, target, line = GET_VCOUNTER;
    u32 *out;
    if (line >= 190) return;
    if (beam_coming < 0) {
        const BeamData *data = __builtin_assume_aligned(eye_beam_data, 2);
        u16 angle = g->eye.angle;
        u16 shake = (g->shake & 2) != 0;
        u16 scroll = (EYE_X - BEAM_X - g->camera.x + (g->camera.x * 3 >> 2) + shake) & 255;
        const u8 *drawing;
        AnimationFrame *frame;
        if (angle < BEAM_FIRST || angle > 192) angle = BEAM_FIRST;
        else if (angle > BEAM_LAST) angle = BEAM_LAST;
        angle -= BEAM_FIRST;
        /* Beginning a drawing takes longer than going on with one. */
        if (line >= 165 || (angle == beam_shown && scroll == beam_scroll)) return;
        beam_coming = angle;
        beam_next_scroll = scroll;
        beam_sent = 0;
        drawing = eye_beam_data + data->frames + data->offset[angle] + 2;
        beam_row = drawing[-2];
        for (count = 0; count < 2; ++count) {
            const BeamRay *ray = (const BeamRay *)(eye_beam_data + data->edges + BEAM_ROWS * 2) + angle + count * 8;
            beam_side[count] = ray->start;
            if (beam_row > ray->first) beam_side[count] += ray->step * (beam_row - ray->first);
        }
        beam_count = drawing[0];
        beam_chunk = drawing[1];
        beam_command = __builtin_assume_aligned(drawing + 2, 2);
        frame = beam_frames[beam_place ^ 1];
        frame->numSprite = *beam_command++;
        for (count = 0; count < frame->numSprite; ++count) {
            FrameVDPSprite *part = &frame->frameVDPSprites[count];
            u16 cover = *beam_command++, width = (cover >> 2 & 3) + 1, height = (cover & 3) + 1;
            part->offsetY = cover >> 9 << 3;
            part->offsetX = (cover >> 4 & 31) << 3;
            part->offsetYFlip = BEAM_ROWS - part->offsetY - height * 8;
            part->offsetXFlip = BEAM_WIDTH - part->offsetX - width * 8;
            part->size = cover & 15;
            part->numTile = width * height;
        }
    }
    line = GET_VCOUNTER;
    if (line >= 206) return;
    count = beam_count - beam_sent;
    if (count > beam_chunk) count = beam_chunk;
    /* Leave time for VBlank bookkeeping even for a chunk of mixed rock tiles. */
    if (count > (210 - line) / 2) count = (210 - line) / 2;
    target = beam_tile + (beam_place ^ 1) * BEAM_TILES + beam_sent;
    if (count) {
        out = DMA_allocateAndQueueDma(DMA_VRAM, target * TILE_SIZE, count * 16, 2);
        if (!out) return;
        draw_beam_tiles(out, count);
        beam_sent += count;
    }
    line = GET_VCOUNTER;
    if (line >= 196) return;
    /* About five rows a scanline. */
    if (draw_beam_edges(eye_beam_data + ((const BeamData *)eye_beam_data)->frames + ((const BeamData *)eye_beam_data)->offset[beam_coming],
                        (208 - line) * 4) && beam_sent == beam_count) {
        beam_place ^= 1;
        beam_shown = beam_coming;
        beam_scroll = beam_next_scroll;
        beam_coming = -1;
    }
}

/* Entry i hides the first i pixels of eight. The sides are in the cone's cell, the columns next to it. */
#define BEAM_MASKS 520
#define BEAM_MASK_0 256
/* Clip the current SGDK frame against the visible bank, never the drawing still in transit. */
static NO_INLINE void light_suit(Game *g)
{
    static bool changed;
    static const AnimationFrame *last_frame;
    static s16 last_x, last_y, last_angle;
    const BeamData *data = __builtin_assume_aligned(eye_beam_data, 2);
    const u8 *lut = eye_beam_data + sizeof(eye_beam_data) - BEAM_MASKS * 4 - 256;
    Sprite *sprite = g->sprite;
    const AnimationFrame *frame = sprite->frame;
    const TileSet *tiles;
    const u8 *span;
    const u32 *src;
    u32 *dst;
    s16 x, y, i;
    if (!frame) return;
    tiles = frame->tileset;
    if (!g->eye_beam || beam_shown < 0 || g->eye.dimming || g->eye.light < 2) {
        if (changed) VDP_loadTileData(tiles->tiles, sprite->attribut & TILE_INDEX_MASK, tiles->numTile, DMA_QUEUE);
        changed = FALSE;
        return;
    }
    span = eye_beam_data + data->frames + data->offset[beam_shown];
    x = sprite->x - g->eye_beam->x;
    y = sprite->y - g->eye_beam->y;
    /* The same pose is still lit in VRAM. In a frame running out, its edge may wait for the next one. */
    if (changed && last_frame == frame &&
        ((x == last_x && y == last_y && beam_shown == last_angle) || GET_VCOUNTER > 160)) return;
    src = tiles->tiles;
    dst = DMA_allocateAndQueueDma(DMA_VRAM, (sprite->attribut & TILE_INDEX_MASK) * TILE_SIZE, tiles->numTile * 16, 2);
    if (!dst) return;
    changed = TRUE;
    last_frame = frame;
    last_x = x;
    last_y = y;
    last_angle = beam_shown;
    for (i = 0; i < frame->numSprite; ++i) {
        const FrameVDPSprite *part = &frame->frameVDPSprites[i];
        s16 left = x + part->offsetX, top = y + part->offsetY;
        s16 height = ((part->size & 3) + 1) * 8, cols = (part->size >> 2) + 1;
        while (cols--) {
            s16 first = top < span[0] ? span[0] - top : 0;
            s16 end = top + height > span[1] ? span[1] + 1 - top : height;
            const u16 *edge;
            const u32 *masks = (const u32 *)(lut + 256) + BEAM_MASK_0 - left;
            s16 rows;
            if (end <= first || left <= -8 || left >= BEAM_WIDTH) { first = height; end = height; }
            for (rows = 0; rows < first; ++rows) *dst++ = *src++;
            rows = end - first;
            if (rows) {
                edge = beam_edges[beam_place] + (top + first - span[0]) * 2;
                --rows;
                /* Two byte lookups per four pixels. Keep transparent rows on the short path. */
                __asm__ volatile (
                    "moveq #0,%%d0\n"
                    "1: move.l (%0),%%d1\n"
                    "beq.s 3f\n"
                    "move.w (%2),%%d2\n"
                    "move.w 2(%2),%%d3\n"
                    "move.l (%4,%%d2.w),%%d2\n"
                    "move.l (%4,%%d3.w),%%d3\n"
                    "eor.l %%d3,%%d2\n"
                    "beq.s 3f\n"
                    "move.b (%0)+,%%d0\n move.b (%5,%%d0.w),(%1)+\n"
                    "move.b (%0)+,%%d0\n move.b (%5,%%d0.w),(%1)+\n"
                    "move.b (%0)+,%%d0\n move.b (%5,%%d0.w),(%1)+\n"
                    "move.b (%0)+,%%d0\n move.b (%5,%%d0.w),(%1)+\n"
                    "not.l %%d2\n beq.s 4f\n"
                    "move.l -4(%1),%%d3\n eor.l %%d3,%%d1\n and.l %%d2,%%d1\n eor.l %%d1,-4(%1)\n"
                    "bra.s 4f\n"
                    "3: move.l %%d1,(%1)+\n addq.l #4,%0\n"
                    "4: addq.l #4,%2\n dbra %3,1b"
                    : "+&a"(src), "+&a"(dst), "+&a"(edge), "+&d"(rows)
                    : "a"(masks), "a"(lut)
                    : "d0", "d1", "d2", "d3", "cc", "memory");
            }
            for (rows = end; rows < height; ++rows) *dst++ = *src++;
            left += 8;
        }
    }
}

/* The colors of the place, plus the light, in the entries of the doors and the platform: they are never on screen with it. */
static void light_room(const Game *g, u16 red, u16 green)
{
    static const struct { u8 to, from; } slots[] = {{3, 16 + 1}, {7, 16 + 4}, {8, 16 + 2}, {11, 16 + 5}, {12, 7}, {13, 6}, {14, 5}};
    static u16 colors[LIT_COUNT], light; /* Until the VBlank; what they were built with. */
    const u16 *rock = g->room->palette_fg->data, *cave = g->room->palette_bg->data;
    u16 i, now = green << 4 | red;
    if (now == light || PAL_isDoingFade()) return;
    light = now;
    memcpy(colors, &cave[LIT_FIRST], sizeof colors);
    if (light) for (i = 0; i < sizeof(slots) / sizeof(slots[0]); ++i)
        colors[slots[i].to - LIT_FIRST] = lit_color(slots[i].from < 16 ? rock[slots[i].from] : cave[slots[i].from - 16], red, green);
    PAL_setColors(16 + LIT_FIRST, colors, LIT_COUNT, DMA_QUEUE);
}

static NO_INLINE void render_eye(Game *g, bool *added)
{
    const MmEye *eye = &g->eye;
    s16 x = eye->x - g->camera.x, y = eye->y - g->camera.y;
    bool shown = on_screen(g, eye->x, eye->y);
    int green, red = mm_eye_light(eye, &green);
    u16 i, drawing = mm_eye_drawing(eye);
    Sprite *sprite;
    for (i = 0; i < 2; ++i) {
        sprite = watcher_sprite(&g->eye_sprites[i], i ? &eye_pupil_sprite : &eye_sprite, shown, SPR_MAX_DEPTH - (i ? 1 : 0), added);
        if (!sprite) continue;
        SPR_setPalette(sprite, i ? PAL1 : PAL0);
        SPR_setFrame(sprite, drawing);
        SPR_setPosition(sprite, x - 16, y - 8);
    }
    light_room(g, red, green);
    /* The light reaches into the picture from outside it. */
    shown = red != 0 && x > -BEAM_WIDTH && x < VIEW_WIDTH + BEAM_X;
    if (!shown) beam_shown = beam_coming = -1;
    else if (beam_shown < 0) shown = FALSE;
    if (shown && !g->eye_beam && !*added) {
        *added = TRUE;
        g->eye_beam = SPR_addSpriteEx(&eye_beam_sprite, 0, 0, TILE_ATTR(PAL1, FALSE, FALSE, FALSE), 0);
        if (g->eye_beam) { SPR_setDepth(g->eye_beam, SPR_MAX_DEPTH); SPR_setAutoAnimation(g->eye_beam, FALSE); }
    }
    if (!g->eye_beam) return;
    if (!shown) { SPR_releaseSprite(g->eye_beam); g->eye_beam = NULL; return; }
    SPR_setFrame(g->eye_beam, beam_place);
    SPR_setVRAMTileIndex(g->eye_beam, beam_tile + beam_place * BEAM_TILES);
    SPR_setPosition(g->eye_beam, x - BEAM_X, y - BEAM_Y);
}

/* The hatch of the ship, in front of her. */
#define HATCH_X 1137
#define HATCH_Y 1102
static NO_INLINE void render_hatch(Game *g)
{
    u16 drawing = mm_ship_hatch(&g->ship);
    Sprite *sprite = passing_sprite(&g->hatch_sprite, &ship_hatch, drawing != 0, SPR_MAX_DEPTH - 2); /* Shut, it is the ship's own. */
    if (!sprite) return;
    SPR_setPalette(sprite, PAL0);
    SPR_setFrame(sprite, drawing);
    SPR_setPosition(sprite, HATCH_X - g->camera.x, HATCH_Y - g->camera.y);
}

static void render_watchers(Game *g, bool *added)
{
    u16 i;
    if (!g->face_count) return;
    for (i = 0; i < g->face_count; ++i) {
        const MmFace *face = &g->faces[i];
        u16 drawing = mm_face_drawing(face);
        s16 x = face->x - 8, y = face->y - 8;
        bool shown = on_screen(g, x, y);
        Sprite *sprite = watcher_sprite(&g->face_sprites[i], &face_sprite, shown && face->side, SPR_MAX_DEPTH, added);
        x -= g->camera.x; y -= g->camera.y;
        if (sprite) {
            SPR_setPalette(sprite, PAL0);
            SPR_setFrame(sprite, drawing);
            SPR_setHFlip(sprite, face->side > 0);
            SPR_setPosition(sprite, x, y);
        }
        sprite = watcher_sprite(&g->glow_sprites[i], &face_glow_sprite, shown && g->glow.step >= 0, SPR_MAX_DEPTH - 1, added);
        if (sprite) {
            SPR_setAnimAndFrame(sprite, drawing, g->glow.step);
            SPR_setHFlip(sprite, face->side > 0);
            SPR_setPosition(sprite, x, y);
        }
    }
    if (g->room_index == EYE_ROOM) render_eye(g, added);
}

/* The glow grows at the cannon tip and blinks; a tap never shows it. */
#define CHARGE_SHOWN_TICKS 16
static void render_charge(Game *g, u16 row)
{
    const SpriteDefinition *definition = g->weapon.upgrades & MM_BEAM_ICE ? &beam_ice_impact_sprite : &beam_impact_sprite;
    Sprite *sprite = g->charge_sprite;
    int charge = g->weapon.charge;
    if (charge < CHARGE_SHOWN_TICKS || g->player.spin_jumping || (g->frame & 2)) {
        hide(sprite);
        return;
    }
    if (sprite->definition != definition) SPR_setDefinition(sprite, definition);
    SPR_setVisibility(sprite, AUTO_FAST);
    SPR_setAutoAnimation(sprite, FALSE);
    SPR_setFrame(sprite, charge >= MM_CHARGE_TICKS / 2);
    SPR_setPosition(sprite, mm_pixel(g->player.x) + player_muzzle[row][0] - g->camera.x - 8,
                    mm_pixel(g->player.y) + player_muzzle[row][1] - g->camera.y - 8);
}

/* The station Samus stands at, or -1. */
static int station_near(const Game *g)
{
    int i, x = mm_pixel(g->player.x) + 20;
    if (!g->player.grounded || g->player.ball) return -1;
    for (i = 0; i < MM_STATION_COUNT; ++i)
        if (g->room_index == stations[i].room && x >= stations[i].x - stations[i].reach && x < stations[i].x + stations[i].reach &&
            mm_pixel(g->player.y) > stations[i].y - 16 && mm_pixel(g->player.y) < stations[i].y + 16) return i;
    return -1;
}

/* The sky of the Landing Site, from the original's tables: bands by their first pixel in the room and how
   fast each one drifts to the left. The bands of a speed share its drift, and the last ones stand still. */
enum { DRIFT_NONE, DRIFT_EARTH, DRIFT_SLOW, DRIFT_FAST, DRIFT_FASTEST, DRIFT_COUNT };
static const u16 sky_speeds[DRIFT_COUNT] = {0, 0x70, 0x80, 0xC0, 0x140};
static const struct { u16 top, drift; } sky_bands[] = {
    {0x000, DRIFT_SLOW}, {0x010, DRIFT_FAST}, {0x038, DRIFT_SLOW}, {0x0D0, DRIFT_FAST}, {0x0E0, DRIFT_SLOW},
    {0x120, DRIFT_FAST}, {0x1A0, DRIFT_SLOW}, {0x1D8, DRIFT_FAST}, {0x238, DRIFT_FASTEST}, {0x268, DRIFT_FAST},
    {0x2A0, DRIFT_SLOW}, {0x2E0, DRIFT_FASTEST}, {0x300, DRIFT_SLOW}, {0x320, DRIFT_FAST}, {0x350, DRIFT_SLOW},
    {0x378, DRIFT_FAST}, {0x3C8, DRIFT_SLOW}, {0x440, DRIFT_EARTH}, {0x460, DRIFT_FAST}, {0x480, DRIFT_SLOW},
    {0x490, DRIFT_NONE}, {0xFFFF, DRIFT_NONE}
};
#define SKY_FIRST_LINE (MM_HUD_ROWS * 8) /* The status bar hides the ones above. */
#define SUPER_SHAKE_TICKS 30 /* Original $93:812B: earthquake timer = 0x1E frames. */
#define SKY_ROWS (VIEW_HEIGHT / 8 + 1)
static u32 sky_scroll[VIEW_HEIGHT - SKY_FIRST_LINE]; /* Plane A and plane B of each line. */

/* The lightning, as the original times it: two flashes, then a shorter one, every 240 ticks, and only while
   Samus is low in the room. It lights entries 5 to 7 of PAL1, the clouds. */
#define LIGHTNING_LOW 896
#define LIGHTNING_WAIT 240
#define LIGHTNING_CYCLE (2 * LIGHTNING_WAIT + 18 + 5)
static const u16 cloud_flash[4][3] = {{0x866, 0x666, 0x888}, {0xCAA, 0xAAA, 0xAAA}, {0xECC, 0xCCC, 0xEEE},
                                         {0xEEE, 0xEEE, 0xEEE}};

static void sync_lightning(Game *g)
{
    static const u8 first[9] = {1, 1, 2, 3, 4, 3, 2, 1, 1}, last[5] = {4, 3, 2, 1, 1};
    const u16 *colors = &g->room->palette_bg->data[5];
    u16 tick = g->lightning, level = 0;
    if (mm_pixel(g->player.y) + 24 < LIGHTNING_LOW) {
        if (tick <= LIGHTNING_WAIT) { g->lightning = 0; return; }
        g->lightning = 0;
    } else {
        if (++g->lightning >= LIGHTNING_CYCLE) g->lightning = 0;
        if (tick < LIGHTNING_WAIT) return;
        tick -= LIGHTNING_WAIT;
        if (tick < 18) level = first[tick < 9 ? tick : tick - 9];
        else if (tick > 18 + LIGHTNING_WAIT - 1) level = last[tick - 18 - LIGHTNING_WAIT];
        else if (tick > 18) return;
    }
    if (level) colors = cloud_flash[level - 1];
    PAL_setColors(16 + 5, colors, 3, DMA_QUEUE);
}

/* A sky is more than its tile map: only the one of the Landing Site has lightning and rain. */
/* The Mellows of a room, up to twelve, share their four drawings: they stay in VRAM, after the room's tiles, and no
   sprite sends its own. Zero when the room has none. */
#define MELLOW_TILES 16
static u16 mellow_tile;

static bool stormy(const room_def *room) { return room->sky && !room->water; }

/* The rain of the Landing Site. The original has a third layer for it, added to the picture; here it is a set of
   hardware sprites in front of the ones of the engine, Samus included. Their two tones are the original's; as they
   cannot be added to what is behind, each sprite takes them from PAL0 over the sky and, darker, from PAL1 over
   the rock. Like the original it is fixed to the screen: 6 px down and 4 or 6 px sideways a tick. Each sprite
   wraps on its own, under the status bar and past the sides. */
#define RAIN_COLUMNS 5
#define RAIN_ROWS (VIEW_HEIGHT / 32)
#define RAIN_SPRITES (RAIN_COLUMNS * RAIN_ROWS)
#define RAIN_FIRST (64 - RAIN_SPRITES) /* The engine keeps the entries below it. Entry 0 is always the front one,
    so the first sprite of the rain and the engine's first one trade places. */
static u16 rain_front; /* Attributes of that sprite of the rain. */
#define RAIN_SPACING 58
#define RAIN_WIDTH (RAIN_COLUMNS * RAIN_SPACING) /* The screen and a sprite. */
#define RAIN_FRAMES 5
#define RAIN_FRAME_TICKS 10

/* Everything but the positions: it only changes with the frame. */
static void draw_rain(const Game *g, u16 frame)
{
    VDPSprite *sprite = &vdpSpriteCache[RAIN_FIRST];
    u16 i, tile = TILE_USER_INDEX + g->room->tileset_fg->numTile + g->room->tileset_bg->numTile + frame * 4 * 16;
    for (i = 0; i < RAIN_SPRITES; ++i, ++sprite) {
        sprite->size = SPRITE_SIZE(4, 4);
        sprite->link = i < RAIN_SPRITES - 1 ? RAIN_FIRST + 1 + i : RAIN_FIRST;
        sprite->attribut = (sprite->attribut & TILE_ATTR_PALETTE_MASK) | (tile + (i & 3) * 16);
    }
    rain_front = (rain_front & TILE_ATTR_PALETTE_MASK) | tile;
}

static void start_rain(Game *g)
{
    static const s16 speeds[4] = {6, -6, 4, -4};
    g->rain_speed = speeds[random() & 3];
    g->rain_x = g->rain_y = g->rain_frame = 0;
    g->rain_ticks = RAIN_FRAME_TICKS;
    draw_rain(g, 0);
}

static void render_rain(Game *g)
{
    VDPSprite *sprite = vdpSpriteCache, front;
    /* A row in four a tick, as a sprite takes five to fall its own height; the ones that wrap do not wait. */
    u16 row, i, x, y, turn = g->frame;
    s16 to_room = g->camera.x - 0x80 + 16, bottom = g->world.rows - 1;
    u16 *attributes;
    bool shade;
    g->rain_y += 6;
    if (g->rain_y >= VIEW_HEIGHT) g->rain_y -= VIEW_HEIGHT;
    g->rain_x += g->rain_speed;
    if ((s16)g->rain_x < 0) g->rain_x += RAIN_WIDTH;
    else if (g->rain_x >= RAIN_WIDTH) g->rain_x -= RAIN_WIDTH;
    if (!--g->rain_ticks) {
        g->rain_ticks = RAIN_FRAME_TICKS;
        if (++g->rain_frame == RAIN_FRAMES) g->rain_frame = 0;
        draw_rain(g, g->rain_frame);
    }
    while (sprite->link) ++sprite; /* The engine writes its entries in order. */
    if (sprite >= &vdpSpriteCache[RAIN_FIRST]) return;
    sprite = &vdpSpriteCache[RAIN_FIRST];
    y = g->rain_y + 0x80;
    for (row = 0; row < RAIN_ROWS; ++row) {
        x = g->rain_x + 0x80 - 32;
        if (row & 1) x += RAIN_SPACING / 2;
        /* The palette of a sprite comes from the tile behind its middle. */
        const u8 *tiles;
        s16 tile_y = (g->camera.y + y - 0x80 + 16) >> 3;
        tiles = &g->world.tiles[g->world.row_at[tile_y < bottom ? tile_y : bottom]];
        shade = !((row + turn) & 3) || (u16)sprite[1].y > y;
        for (i = 0; i < RAIN_COLUMNS; ++i, ++sprite) {
            u16 moved;
            if (x >= RAIN_WIDTH + 0x80 - 32) x -= RAIN_WIDTH;
            moved = x - sprite->x + 8;
            sprite->y = y;
            sprite->x = x;
            if (shade || moved > 16) {
                s16 column = (s16)(to_room + x) >> 3;
                attributes = i || row ? &sprite->attribut : &rain_front;
                *attributes = (*attributes & ~TILE_ATTR_PALETTE_MASK) |
                    ((u16)column >= (u16)g->world.columns || tiles[column] == 1 ? TILE_ATTR(PAL0, FALSE, FALSE, FALSE) : TILE_ATTR(PAL1, FALSE, FALSE, FALSE));
            }
            x += RAIN_SPACING;
        }
        y += 32;
        if (y >= VIEW_HEIGHT + 0x80) y -= VIEW_HEIGHT;
    }
    front = vdpSpriteCache[0];
    vdpSpriteCache[0] = vdpSpriteCache[RAIN_FIRST];
    vdpSpriteCache[0].size = SPRITE_SIZE(4, 4);
    vdpSpriteCache[0].link = RAIN_FIRST + 1;
    vdpSpriteCache[0].attribut = rain_front;
    vdpSpriteCache[RAIN_FIRST] = front;
    DMA_queueDmaFast(DMA_VRAM, &vdpSpriteCache[RAIN_FIRST], VDP_SPRITE_TABLE + RAIN_FIRST * sizeof(VDPSprite),
                     RAIN_SPRITES * sizeof(VDPSprite) / 2, 2);
}

static void draw_sky_row(const Game *g, u16 row, TransferMethod method)
{
    const u16 *tiles = &g->room->sky->tilemap[row * 32];
    u16 base = TILE_ATTR_FULL(PAL1, FALSE, FALSE, FALSE, TILE_USER_INDEX + g->room->tileset_fg->numTile);
    VDP_setTileMapDataRowEx(BG_B, tiles, base, row & 31, 0, 32, method);
    VDP_setTileMapDataRowEx(BG_B, tiles, base, row & 31, 32, 32, method);
}

/* Brings the rows the camera reaches: the sky is taller than the plane. */
static void follow_sky(Game *g)
{
    s16 row = g->camera.y >> 3, moved = row - g->sky_row;
    u16 i;
    if (g->sky_row < 0 || moved > 4 || moved < -4) { /* A new place: the whole screen. */
        SYS_disableInts();
        for (i = 0; i < SKY_ROWS; ++i) draw_sky_row(g, row + i, CPU);
        SYS_enableInts();
    } else {
        for (; moved > 0; --moved) draw_sky_row(g, row + SKY_ROWS - moved, DMA_QUEUE);
        for (; moved < 0; ++moved) draw_sky_row(g, row - moved - 1, DMA_QUEUE);
    }
    g->sky_row = row;
    VDP_setVerticalScrollVSync(BG_B, g->camera.y);
}

/* The cave behind a room goes at 3/4 of the camera, as in the original. It is 256x256 px: two copies fill the
   plane, which then wraps by itself and only needs to be drawn once. */
static void render_cave(Game *g, s16 shake)
{
    u16 *cells = (u16 *)sky_scroll, row; /* The room has no sky: its table is free to hold two rows. */
    if (g->sky_row < 0) {
        SYS_disableInts();
        for (row = 0; row < 32; ++row) {
            if (!(row & 1)) MAP_getTilemapRect(g->background, 0, row >> 1, 16, 1, FALSE, cells);
            VDP_setTileMapDataRow(BG_B, cells + (row & 1) * 32, row, 0, 32, CPU);
            VDP_setTileMapDataRow(BG_B, cells + (row & 1) * 32, row, 32, 32, CPU);
        }
        SYS_enableInts();
        g->sky_row = 0;
    }
    VDP_setHorizontalScrollVSync(BG_B, -((g->camera.x * 3 >> 2) + shake));
    VDP_setVerticalScrollVSync(BG_B, (g->camera.y * 3 >> 2) + shake);
}

static void send_sky_scroll(void)
{
    DMA_queueDma(DMA_VRAM, sky_scroll, VDP_HSCROLL_TABLE + SKY_FIRST_LINE * 4, sizeof sky_scroll / 2, 2);
}

/* A room with water: the cave behind goes at 3/4 of the camera, as in the original, and the water with it. The
   water also drifts to the left, with a wave that comes down a line every 10 ticks. */
#define WAVE_TICKS 10
#define WATER_DRIFT 64 /* 1/256 px a tick. */
#define WAVE_LINES 8
static void render_water(Game *g)
{
    static const s8 wave[WAVE_LINES] = {0, 1, 1, 0, 0, -1, -1, 0};
    u32 *out = sky_scroll, across = (u32)(u16)-g->camera.x << 16, lines[WAVE_LINES];
    s16 surface = g->room->water - g->camera.y, line, first = MM_HUD_ROWS * 8, i;
    u32 cave = across | (u16)(-(g->camera.x * 3 >> 2) & 0x3FF);
    follow_sky(g);
    if (++g->wave_ticks == WAVE_TICKS) { g->wave_ticks = 0; ++g->wave_phase; }
    g->sky_drift[0] += WATER_DRIFT;
    for (line = SKY_FIRST_LINE; line < VIEW_HEIGHT && line < surface; ++line) *out++ = cave;
    for (i = 0; i < WAVE_LINES; ++i)
        lines[i] = across | (u16)((-g->camera.x - (g->sky_drift[0] >> 8) + wave[(line - surface + i - g->wave_phase) & (WAVE_LINES - 1)]) & 0x3FF);
    for (; line <= VIEW_HEIGHT - WAVE_LINES; line += WAVE_LINES) {
        *out++ = lines[0]; *out++ = lines[1]; *out++ = lines[2]; *out++ = lines[3];
        *out++ = lines[4]; *out++ = lines[5]; *out++ = lines[6]; *out++ = lines[7];
    }
    for (i = 0; line < VIEW_HEIGHT; ++line) *out++ = lines[i++];
    send_sky_scroll();
    /* The status bar keeps its colors, with the row of the message too. */
    if (g->door_prompt_ticks) first += 8;
    water_line(surface > first ? surface : first);
}

static void render_sky(Game *g)
{
    s16 y;
    u16 i, band = 0;
    u32 *out = sky_scroll, across = (u32)(u16)-g->camera.x << 16;
    follow_sky(g);
    for (i = 0; i < DRIFT_COUNT; ++i) g->sky_drift[i] += sky_speeds[i];
    y = g->camera.y + SKY_FIRST_LINE;
    while (sky_bands[band + 1].top <= (u16)y) ++band;
    for (i = VIEW_HEIGHT - SKY_FIRST_LINE; i; ++band) {
        u32 line = across | (u16)(-(g->sky_drift[sky_bands[band].drift] >> 8) & 0x3FF);
        u16 lines = sky_bands[band + 1].top - y;
        if (lines > i) lines = i;
        i -= lines; y += lines;
        for (; lines >= 8; lines -= 8) {
            *out++ = line; *out++ = line; *out++ = line; *out++ = line;
            *out++ = line; *out++ = line; *out++ = line; *out++ = line;
        }
        while (lines--) *out++ = line;
    }
    send_sky_scroll();
    sync_lightning(g);
}

static void add_steps(Game *g, int x, int y, s16 front, s16 back, s16 delay)
{
    int slot;
    mm_effect_add(&g->effects, MM_EFFECT_STEP, x + back, y, 0);
    slot = mm_effect_add(&g->effects, MM_EFFECT_STEP, x + front, y, 0);
    if (slot >= 0) g->effects.effects[slot].age = -delay;
}

/* Two drops where the feet of a Samus that walks on the shore touch the ground, the front one 2 ticks later. */
static void shore_steps(Game *g)
{
    int x = mm_pixel(g->player.x) + (g->player.hitbox.left + g->player.hitbox.right) / 2;
    int y = mm_pixel(g->player.y) + g->player.hitbox.bottom - 5;
    if (g->player.facing_left) add_steps(g, x, y, -12, 8, 2);
    else add_steps(g, x, y, 12, -8, 2);
}

/* Whether what is left of the frame is better kept for the sprites. */
static bool late(const Game *g)
{
    u16 line = GET_VCOUNTER;
    return line > (g->hud_wait < HUD_WAIT_TICKS ? LATE_LINE : LATEST_LINE) && line < VIEW_HEIGHT;
}

static void render(Game *g)
{
    int i, left, right, top, bottom;
    const MmEnemy *enemy;
    bool ice, added = FALSE, new_line;
    int x = mm_pixel(g->player.x), y = mm_pixel(g->player.y);
    MmRect world_bounds = {0, 0, g->room->map_width, g->room->map_height};
    MmRect bounds = mm_camera_bounds(x + 20, y + 28, world_bounds,
        g->room->camera_zones, g->room->camera_zone_count);
    /* Left is its own row, not a flip: the facing picks the row of the action. */
    u16 side = g->player.facing_left ? 1 : 0;
    u16 animation = samus_row(g);
    /* Under water every drawing lasts 3 ticks more. */
    s16 drag = g->player.wet ? MM_WATER_FRAME_TICKS : 0, longest = 0; /* Ticks of a drawing, if there is a limit. */
    bool rolling = animation == PLAYER_ANIM_BALL_R + side;
    s16 shake = g->shake && (g->shake & 2) ? 1 : 0;
    MmCamera base = g->camera;
    /* 965B: screen 4 is closed until the scroll PLM at block (84,12). */
    if (g->room_index == ROOM_CRATERIA_10 && !g->statue_scroll) {
        int center = x + 20, feet = y + g->player.hitbox.bottom;
        if (center >= 1344 && center < 1360 && feet > 192 && feet <= 208)
            g->statue_scroll = TRUE;
        else if (center >= 1280) bounds.left = 1280;
        else bounds.right = 1024;
    }
    if (g->room_index == ROOM_CRATERIA_7) {
        g->shaft_open = mm_shaft_open(g->shaft_open, x + 20, y + g->player.hitbox.bottom);
        if (!g->shaft_open) bounds.bottom = VIEW_HEIGHT;
        else {
            bounds.left = 256;
            bounds.right = 512;
        }
    }
    if (g->ride) { /* The picture follows the shaft; the floor below is the one of the platform at rest. */
        const RoomElevator *way = g->room->elevator;
        bounds = mm_camera_bounds(way->x, way->y - SAMUS_FEET + 28, world_bounds, g->room->camera_zones, g->room->camera_zone_count);
        bounds.top = 0;
        bounds.left = way->x & ~(VIEW_WIDTH - 1);
        bounds.right = bounds.left + VIEW_WIDTH;
    }
    g->camera = mm_camera(x + 20, y + 28, VIEW_WIDTH, VIEW_HEIGHT, bounds);
    if (g->sky_row >= 0) g->camera = mm_camera_ease(base, g->camera); /* Not on the first drawing of a room. */
    base = g->camera;
    g->camera.x += shake;
    g->camera.y += shake;
    sync_shot_palette(g);
    sync_suit_palette(g);
    /* Once she has control again, Samus blinks for as long as nothing can hurt her. */
    SPR_setVisibility(g->sprite, g->ship.sink == MM_SHIP_DEPTH || (g->health.invulnerable > 0 && !g->health.stun && (g->health.invulnerable & 1)) ?
                                 HIDDEN : VISIBLE);
    new_line = g->foreground->lastXT != g->camera.x >> 4 || g->foreground->lastYT != g->camera.y >> 4;
    MAP_scrollTo(g->foreground, g->camera.x, g->camera.y);
    if (g->room->water) render_water(g);
    else if (g->room->sky) render_sky(g);
    else render_cave(g, shake);
    SPR_setPosition(g->sprite, x - g->camera.x - SAMUS_DRAW_X, y + g->ship.sink - g->camera.y - SAMUS_DRAW_Y);
    if (animation != g->animation) {
        if (g->animation != 0xFFFF && walk_row(animation) && walk_row(g->animation))
            SPR_setAnimAndFrame(g->sprite, animation, g->sprite->frameInd);
        else
            SPR_setAnim(g->sprite, animation);
        g->animation = animation;
    }
    if (!spin_row(animation)) g->spin_frame = g->spin_ticks = 0;
    if (g->player.moonwalk_ticks) {
        SPR_setAutoAnimation(g->sprite, FALSE);
        SPR_setFrame(g->sprite, (g->player.moonwalk_ticks - 1) / MM_MOONWALK_FRAME_TICKS);
    } else if (g->player.pose == MM_POSE_WALL_KICK) {
        /* Original wall frames 3..10 reuse the eight spin drawings (sheet frames 1..8). */
        SPR_setAutoAnimation(g->sprite, FALSE);
        SPR_setFrame(g->sprite, g->player.jump_frame < 2 ? g->player.jump_frame : g->player.jump_frame - 2);
    } else if ((animation & ~1) == PLAYER_ANIM_MORPH_R || (animation & ~1) == PLAYER_ANIM_UNMORPH_R) {
        SPR_setAutoAnimation(g->sprite, FALSE);
        SPR_setFrame(g->sprite, g->player.pose_timer <= MM_MORPH_TICKS / 2 + drag);
    } else if ((animation & ~1) == PLAYER_ANIM_LAND_R || (animation & ~1) == PLAYER_ANIM_SPIN_LAND_R ||
               (animation & ~1) == PLAYER_ANIM_LAND_SHOOT_R) {
        SPR_setAutoAnimation(g->sprite, FALSE);
        SPR_setFrame(g->sprite, g->player.pose == MM_POSE_LAND && g->player.pose_timer <= 2 + drag ? 1 : 0);
    } else if ((animation & ~1) == PLAYER_ANIM_KNOCKBACK_R) {
        SPR_setAutoAnimation(g->sprite, FALSE);
        SPR_setFrame(g->sprite, g->player.stun <= MM_HIT_STUN_TICKS / 2);
    } else if ((animation & ~1) == PLAYER_ANIM_TURN_R || (animation & ~1) == PLAYER_ANIM_TURN_AIR_R) {
        SPR_setAutoAnimation(g->sprite, FALSE);
        /* Three drawings; getting wet or dry half way through may leave more ticks than they have. */
        SPR_setFrame(g->sprite, g->player.turn_pose_ticks > 2 * (2 + drag) ? 0 : g->player.turn_pose_ticks > 2 + drag ? 1 : 2);
    } else if (animation == PLAYER_ANIM_JUMP_UP_R + side) {
        /* These frames follow the simulation, including PAL's extra ticks, rather than looping. */
        SPR_setAutoAnimation(g->sprite, FALSE);
        SPR_setFrame(g->sprite, g->player.jump_frame);
    } else if (spin_row(animation)) {
        /* The spin strip is driven by the simulation clock, not the sprite timer: a facing
           flip swaps rows, and SPR_setAnim would restart the rotation from frame 0 (B8). */
        SPR_setAutoAnimation(g->sprite, FALSE);
        if (g->spin_frame >= g->sprite->definition->animations[animation]->numFrame) g->spin_frame = 0; /* The water changed the strip. */
        SPR_setFrame(g->sprite, g->spin_frame);
        /* The upgraded spins turn a frame a tick, as in the public disassembly. */
        if (++g->spin_ticks >= spin_frame_ticks(animation, g->spin_frame) + drag) {
            g->spin_ticks = 0;
            if (++g->spin_frame >= g->sprite->definition->animations[animation]->numFrame)
                g->spin_frame = (animation & ~1) == PLAYER_ANIM_SPIN_R ? 0 : 1;
            if (g->spin_frame <= 1) g->spin_turned = TRUE;
        }
    } else if (rolling) {
        /* The ball only turns while it moves, and a turn takes about the time it rolls its own
           circumference (16 px * pi at 2.75 px/tick): 2 ticks a frame. */
        SPR_setAutoAnimation(g->sprite, g->player.vx != 0);
        longest = 2;
    } else {
        SPR_setAutoAnimation(g->sprite, TRUE);
    }
    /* Shorten the walk cycle as dash momentum builds. */
    if (walk_row(animation) && g->player.run_extra) longest = 3;
    if (animation != g->drawn_animation || g->sprite->frameInd != g->drawn_frame) {
        g->drawn_animation = animation;
        g->drawn_frame = g->sprite->frameInd;
        if (longest && g->sprite->timer > longest) g->sprite->timer = longest;
        if (g->sprite->timer) g->sprite->timer += drag;
        if (!drag && walk_row(animation) && (g->drawn_frame == 3 || g->drawn_frame == 8) &&
            (g->room->water || stormy(g->room) || g->room_index == ROOM_CRATERIA_7)) shore_steps(g);
    } else if (longest && !drag && g->sprite->timer > longest) g->sprite->timer = longest;
    /* Full transparent door sprites preserve the room underlay and occlude Samus
       at the metal jamb. */
    for (i = 0; i < g->door_lock_count; ++i) {
        Sprite *sprite = g->door_sprites[i];
        const RoomDoorDef *door = &g->room->doors[i];
        if (!sprite) continue;
        if (!on_screen(g, door->position.x, door->position.y)) { hide(sprite); continue; }
        SPR_setVisibility(sprite, AUTO_FAST);
        SPR_setAutoAnimation(sprite, FALSE);
        SPR_setFrame(sprite, mm_lock_frame(&g->door_locks[i]));
        SPR_setHFlip(sprite, door->facing == ROOM_DOOR_FACING_LEFT);
        SPR_setVFlip(sprite, door->facing == ROOM_DOOR_FACING_DOWN);
        SPR_setPosition(sprite, door->position.x - g->camera.x, door->position.y - g->camera.y);
    }
    left = (g->camera.x - 32) * MM_UNIT; right = (g->camera.x + VIEW_WIDTH + 8) * MM_UNIT;
    top = (g->camera.y - 32) * MM_UNIT; bottom = (g->camera.y + VIEW_HEIGHT + 8) * MM_UNIT;
    ice = g->shot_colors == beam_ice_sprite.palette->data;
    for (i = 0, enemy = g->enemies.enemies; i < MM_ENEMY_MAX; ++i, ++enemy) { /* Past the count too: a room may leave sprites to give back. */
        const EnemyArt *art;
        const SpriteDefinition *definition;
        Sprite *sprite = g->enemy_sprites[i];
        s16 draw_x, draw_y;
        u16 attributes;
        bool hflip, vflip = FALSE;
        if (enemy->far && !sprite) continue;
        /* A room has more enemies than the sprite tiles can hold, so only the ones on screen own a sprite.
           If the tiles ever run out, the enemy shows up as soon as another one gives them back. */
        if (i >= g->enemies.count || !enemy->active || enemy->x <= left || enemy->x >= right ||
            enemy->y <= top || enemy->y >= bottom || !enemy_art[enemy->kind].definition ||
            (enemy->kind == MM_ENEMY_ZEBBO && !enemy->awake) ||
            (enemy->kind == MM_ENEMY_ALCOON && enemy->state == MM_ALCOON_WAIT)) { /* Inside the ground. */
            if (sprite) { SPR_releaseSprite(sprite); g->enemy_sprites[i] = NULL; }
            continue;
        }
        art = &enemy_art[enemy->kind];
        definition = art->definition;
        draw_x = art->draw_x; draw_y = art->draw_y;
        hflip = !enemy->facing_left;
        if (!sprite) {
            if (added) continue; /* One new sprite a frame: each costs up to a tenth of it. */
            added = TRUE;
            sprite = enemy->kind == MM_ENEMY_MELLOW ?
                SPR_addSpriteEx(definition, 0, 0, TILE_ATTR_FULL(PAL1, FALSE, FALSE, FALSE, mellow_tile), 0) :
                SPR_addSprite(definition, 0, 0, TILE_ATTR(PAL1, FALSE, FALSE, FALSE));
            if (!sprite) continue;
            SPR_setDepth(sprite, SPR_MAX_DEPTH - 3);
            SPR_setAutoAnimation(sprite, FALSE);
            g->enemy_sprites[i] = sprite;
        }
        if (art->wall) { /* The other wall mirrors the wall strip; the ceiling turns the floor strip over. */
            hflip = enemy->back == MM_BACK_RIGHT;
            vflip = enemy->back == MM_BACK_DOWN;
            if (hflip || enemy->back == MM_BACK_LEFT) { definition = art->wall; draw_x = art->wall_x; draw_y = art->wall_y; }
        }
        else if (enemy->kind == MM_ENEMY_MAW) { hflip = enemy->back > 4; vflip = enemy->back >= 3 && enemy->back <= 5; }
        if (sprite->definition != definition) SPR_setDefinition(sprite, definition);
        if (enemy->kind == MM_ENEMY_MELLOW) {
            u16 frame = divu(enemy->age, MELLOW_FRAME_TICKS) & 3;
            if (sprite->frameInd != frame) { SPR_setFrame(sprite, frame); SPR_setVRAMTileIndex(sprite, mellow_tile + frame * 4); }
        } else SPR_setFrame(sprite, enemy_frame(enemy, art));
        /* The ice palette mirrors the room's, entry by entry; the last second blinks as a warning. */
        attributes = TILE_ATTR(ice && (enemy->frozen > 60 || (enemy->frozen & 4)) ? PAL3 : PAL1, FALSE, vflip, hflip);
        if ((sprite->attribut ^ attributes) & (TILE_ATTR_VFLIP_MASK | TILE_ATTR_HFLIP_MASK | TILE_ATTR_PALETTE_MASK)) {
            SPR_setVFlip(sprite, vflip);
            SPR_setHFlip(sprite, hflip);
            SPR_setPalette(sprite, attributes >> 13 & 3);
        }
        SPR_setPosition(sprite, mm_pixel(enemy->x) - g->camera.x - draw_x, mm_pixel(enemy->y) + enemy->sink - g->camera.y - draw_y);
    }
    if (g->enemies.maws) render_maws(g, &added);
    render_wings(g);
    for (i = 0; i < MM_FIREBALL_MAX; ++i) {
        const MmFireball *fireball = &g->enemies.fireballs[i];
        Sprite *sprite = g->fireball_sprites[i];
        bool acid = fireball->kind >= MM_THROWN_ACID;
        const SpriteDefinition *definition = acid ? &acid_sprite :
            fireball->kind == MM_THROWN_CHIP ? &skree_chip_sprite : &fireball_sprite;
        s16 x, y;
        if (!fireball->active && !sprite) continue;
        x = mm_pixel(fireball->x) - g->camera.x - (acid ? 24 : 4); y = mm_pixel(fireball->y) - g->camera.y - (acid ? 8 : 4);
        if (!fireball->active || x <= (acid ? -48 : -8) || x >= VIEW_WIDTH || y <= (acid ? -16 : -8) || y >= VIEW_HEIGHT ||
            (sprite && sprite->definition != definition)) { /* The slot changed kind. */
            if (sprite) { SPR_releaseSprite(sprite); g->fireball_sprites[i] = NULL; }
            continue;
        }
        if (!sprite) {
            if (added) continue; /* A dying Skree throws four chips at once. */
            added = TRUE;
            g->fireball_sprites[i] = sprite = SPR_addSprite(definition, 0, 0, TILE_ATTR(PAL1, FALSE, FALSE, FALSE));
            if (!sprite) continue;
            SPR_setDepth(sprite, SPR_MAX_DEPTH - 4);
            SPR_setAutoAnimation(sprite, FALSE);
        }
        if (definition == &fireball_sprite) SPR_setFrame(sprite, (fireball->age / FIREBALL_FRAME_TICKS) & 3);
        else if (acid) {
            u16 age = fireball->age;
            SPR_setFrame(sprite, fireball->kind == MM_THROWN_SPLASH ?
                (age < 12 ? 5 : age < 22 ? 6 : age < 32 ? 7 : age < 40 ? 8 : 9) :
                age >= MM_ACID_MOUTH_TICKS ? 4 : age < 3 ? 0 : age < 6 ? 1 : age < 10 ? 2 : 3);
            if (fireball->vx) SPR_setHFlip(sprite, fireball->vx > 0); /* A splash keeps the side it flew to. */
        }
        SPR_setPosition(sprite, x, y);
    }
    render_platform(g);
    render_watchers(g, &added);
    if (g->ship.state != MM_SHIP_IDLE || g->hatch_sprite) render_hatch(g);
    render_drops(g);
    render_effects(g);
    for (i = 0; i < g->room->item_count && i < MM_ROOM_MAX_ITEMS; ++i) {
        Sprite *sprite = g->item_sprites[i];
        if (!sprite) continue;
        if (!on_screen(g, g->room->items[i].x, g->room->items[i].y)) { hide(sprite); continue; }
        SPR_setVisibility(sprite, AUTO_FAST);
        SPR_setFrame(sprite, (g->frame / MM_ITEM_FRAME_TICKS) & 1);
        SPR_setPosition(sprite, g->room->items[i].x - g->camera.x, g->room->items[i].y - g->camera.y);
    }
    {
        MmRect body = {x + g->player.hitbox.left, y + g->player.hitbox.top,
                       x + g->player.hitbox.right, y + g->player.hitbox.bottom};
        /* The name of a new item comes before the text of a door. */
        const char *prompt = g->item_message;
        for (i = 0; i < g->door_lock_count && !prompt; ++i) {
            const RoomDoorDef *door = &g->room->doors[i];
            /* Open but with no room built behind it: Samus can walk to the far edge and stop. */
            if (g->door_locks[i].state == MM_DOOR_OPEN && door->target_room == ROOM_NO_CONNECTION &&
                mm_door_touched(body, door->position.x, door->position.y, door->facing))
                prompt = DOOR_NOT_BUILT_TEXT;
        }
        if (g->door_prompt_ticks && !--g->door_prompt_ticks) draw_message(g, NULL);
        if (prompt != g->door_prompt) {
            draw_message(g, prompt);
            g->door_prompt = prompt;
            g->door_prompt_ticks = !prompt ? 0 : prompt == g->item_message ? ITEM_MESSAGE_TICKS : 120;
        }
    }
    for (i = 0; i < MM_BEAM_COUNT; ++i) {
        const MmBeam *beam = &g->weapon.beams[i];
        Sprite *sprite = g->beam_sprites[i];
        const SpriteDefinition *definition;
        bool beam_shot, hit, ice, orb;
        if (!beam->active && (!beam->impact_ticks || beam->kind != MM_SHOT_BEAM)) { hide(sprite); continue; }
        beam_shot = beam->kind == MM_SHOT_BEAM;
        hit = beam_shot && beam->impact_ticks != 0;
        ice = (beam->beam & MM_BEAM_ICE) != 0;
        orb = beam_shot && !hit && (beam->beam & MM_BEAM_CHARGED); /* The first impact drawings. */
        definition = !beam_shot ? &missile_sprite :
            hit || orb ? (ice ? &beam_ice_impact_sprite : &beam_impact_sprite) : (ice ? &ice_definition : &beam_definition);
        SPR_setVisibility(sprite, AUTO_FAST);
        {
            int offset = beam_shot && !hit && !orb ? 4 : 8, shot_x, shot_y;
            mm_beam_point(beam, &shot_x, &shot_y);
            if (sprite->definition != definition) SPR_setDefinition(sprite, definition);
            SPR_setAutoAnimation(sprite, FALSE);
            SPR_setFrame(sprite, hit ? (MM_IMPACT_TICKS - beam->impact_ticks) / 2 : orb ? 1 + (beam->age >> 1 & 1) :
                shot_direction(beam) + (beam->kind == MM_SHOT_SUPER ? 8 : 0));
            SPR_setPosition(sprite, (hit ? beam->impact_x : shot_x) - g->camera.x - offset,
                            (hit ? beam->impact_y : shot_y) - g->camera.y - offset);
        }
    }
    render_charge(g, animation);
    render_bombs(g);
    /* The bar can wait for a frame that does not bring in a line of the room, and that is not running out. */
    if ((!new_line && !late(g)) || ++g->hud_wait > HUD_WAIT_LIMIT) {
        g->hud_wait = 0;
        draw_hud(g, FALSE);
        draw_map(g, FALSE);
    }
    if (g->locked) sync_lock_colors(g);
    SPR_update();
    if (g->room_index == EYE_ROOM) {
        int green;
        light_suit(g);
        if (mm_eye_light(&g->eye, &green) && g->eye.x - g->camera.x > -BEAM_WIDTH &&
            g->eye.x - g->camera.x < VIEW_WIDTH + BEAM_X) stream_beam(g);
    }
    if (stormy(g->room)) render_rain(g);
    if (torizo_room(g)) {
        render_torizo(g);
        sync_torizo_colors(g);
        sync_torizo_tiles(g);
    }
#if MM_DEBUG_OVERLAY
    draw_debug_overlay(g);
#endif
    g->camera = base;
}

/* Everything that belongs to the room itself: collision, Samus, her shots and the doors. */
#define SOLID_MARGIN 64
static void sync_solids(Game *g)
{
    int x = mm_pixel(g->player.x), y = mm_pixel(g->player.y), n;
    u16 i, count = 0;
    const MmEnemy *e;
    /* The door of the Bomb Torizo stays open until she takes the bombs, and a little longer. */
    if (g->torizo.state == MM_TORIZO_CRUMBLING && g->torizo.ticks == TORIZO_SEAL_TICKS) g->sealed = TRUE;
    if (g->arrival_door >= 0 && (g->sealed || g->torizo.state < MM_TORIZO_STATUE || g->torizo.state > MM_TORIZO_CRUMBLING)) {
        MmDoorLock *lock = &g->door_locks[g->arrival_door];
        MmRect cap = g->door_caps[g->arrival_door];
        if (x + g->player.hitbox.right <= cap.left || x + g->player.hitbox.left >= cap.right ||
            y + g->player.hitbox.bottom <= cap.top || y + g->player.hitbox.top >= cap.bottom) {
            lock->state = MM_DOOR_CLOSING;
            lock->ticks = -1; /* The tick below starts the first image. */
            g->arrival_door = -1;
        }
    }
    for (i = 0; i < g->door_lock_count; ++i) {
        MmDoorLock *lock = &g->door_locks[i];
        if ((lock->state != MM_DOOR_CLOSED && lock->state != MM_DOOR_OPEN) || lock->flash) mm_lock_tick(lock);
    }
    /* Only the caps around the picture: every collision test goes through this list, and nothing moves farther. */
    {
        s16 left = g->camera.x - SOLID_MARGIN, right = g->camera.x + VIEW_WIDTH + SOLID_MARGIN;
        s16 top = g->camera.y - SOLID_MARGIN, bottom = g->camera.y + VIEW_HEIGHT + SOLID_MARGIN;
        const MmRect *cap = g->door_caps;
        /* The picture has yet to reach her when she enters a room. */
        if (x < left) left = x - SOLID_MARGIN;
        if (x > right) right = x + SOLID_MARGIN;
        if (y < top) top = y - SOLID_MARGIN;
        if (y > bottom) bottom = y + SOLID_MARGIN;
        for (i = 0; i < g->door_lock_count; ++i, ++cap)
            if (cap->bottom > top && cap->top < bottom && cap->right > left && cap->left < right &&
                mm_lock_solid(&g->door_locks[i])) g->door_solids[count++] = *cap;
        g->door_solid_count = count;
    }
    /* A frozen enemy is a block to stand on, unless Samus is already inside it. */
    for (n = g->enemies.count, e = g->enemies.enemies; n > 0; --n, ++e) {
        MmRect r;
        if (!e->frozen || !e->active) continue;
        r = mm_enemy_rect(e);
        if (r.left < x + g->player.hitbox.right && r.right > x + g->player.hitbox.left &&
            r.top < y + g->player.hitbox.bottom && r.bottom > y + g->player.hitbox.top) continue;
        g->door_solids[count++] = r;
    }
    g->world.solids = g->door_solids;
    g->world.solid_count = count;
}

static void enter_room(Game *g, const room_def *room, u16 room_index, int x, int y, int open_door)
{
    u16 i;
    int node;
    g->room = room;
    g->room_index = room_index;
    g->shaft_open = FALSE;
    g->statue_scroll = FALSE;
    g->ride = MM_RIDE_NONE;
    g->front = FALSE;
    g->platform_y = room->elevator ? room->elevator->y * MM_UNIT : 0;
    node = mm_world_node_of_room(world_nodes, WORLD_NODE_COUNT, room_index);
    g->map_node = node == MM_NO_NODE ? NULL : &world_nodes[node];
    if (g->map_node) g->area = g->map_node->area;
    g->map_column = g->map_row = -1; /* Forces the mini-map to be drawn. */
    g->animation = g->drawn_animation = 0xFFFF;
    g->spin_turned = FALSE;
    mm_weapon_clear_shots(&g->weapon);
    mm_bombs_init(&g->bombs);
    memset(g->broken_blocks, 0, sizeof g->broken_blocks);
    occlusion_holes = FALSE;
    {
        /* Once she has the bombs there is no statue. */
        bool taken = room_index == TORIZO_ROOM && mm_item_collected(&g->progress, room->items[0].flag);
        mm_torizo_init(&g->torizo, room_index == TORIZO_ROOM && !taken);
        if (taken) { memset(g->broken_blocks, 1, room->block_count); occlusion_holes = TRUE; }
    }
    init_watchers(g);
    mm_ship_init(&g->ship);
    g->sealed = g->unsealed = FALSE;
    g->torizo_colors = g->door_colors = 0; /* The palette of the room starts with them. */
    g->world.broken = g->broken_blocks;
    g->world.tiles = room->map_collision;
    g->world.row_at = room->map_rows;
    g->world.columns = room->map_width / MM_TILE;
    g->world.rows = room->map_height / MM_TILE;
    g->world.water = room->water;
    g->locked = FALSE;
    g->lock_shown = NULL;
    g->door_lock_count = room->door_count < MM_ROOM_MAX_DOORS ? room->door_count : MM_ROOM_MAX_DOORS;
    for (i = 0; i < g->door_lock_count; ++i) {
        const RoomDoorDef *door = &room->doors[i];
        mm_lock_init(&g->door_locks[i], i == open_door);
        g->lock_colors[i] = g->progress.doors & door_flag(room_index, i) ? ROOM_DOOR_BLUE : door->color;
        if (g->lock_colors[i] != ROOM_DOOR_BLUE) g->locked = TRUE;
        g->door_caps[i] = mm_door_cap(door->position.x, door->position.y, door->facing);
    }
    mm_samus_init(&g->player, x, y);
    mm_progress_apply(&g->progress, &g->player, &g->weapon);
    mm_enemy_pool_init(&g->enemies);
    g->arrival_door = -1;
    sync_solids(g);
    g->arrival_door = open_door;
    g->held = FALSE;
    mm_drop_init(&g->drops);
    mm_effects_init(&g->effects);
    g->shake = 0;
    for (i = 0; i < room->enemy_spawn_count && i < MM_ENEMY_MAX; ++i)
        mm_enemy_spawn(&g->enemies, room->enemy_spawns[i].kind,
                       room->enemy_spawns[i].position.x, room->enemy_spawns[i].position.y,
                       room->enemy_spawns[i].param);
}

static bool room_has_mellows(const room_def *room)
{
    u16 i;
    for (i = 0; i < room->enemy_spawn_count; ++i) if (room->enemy_spawns[i].kind == MM_ENEMY_MELLOW) return TRUE;
    return FALSE;
}

/* Foreground tiles, then background tiles, from the start of the user VRAM. CPU transfers keep
   setup from queuing data across buffer resizing; interrupts are off around the call. */
u16 game_room_tiles(void)
{
    /* The SGDK counts the first tile of the sprites as the user's last one. */
    return TILE_USER_LENGTH - 1 - MM_HUD_TILE_COUNT;
}

bool game_room_fits_vram(const room_def *room)
{
    return room->tileset_fg->numTile + room->tileset_bg->numTile + (stormy(room) ? rain_tiles.numTile : 0) +
        (room_has_mellows(room) ? MELLOW_TILES : 0) + (room == room_get(TORIZO_ROOM) ? MM_TORIZO_TILES : 0) +
        (room == room_get(EYE_ROOM) ? 2 * BEAM_TILES : 0) <= game_room_tiles();
}

/* The full 32x64 frame of a horizontal door is foreground, including the
   top/bottom lips one tile beyond it. This keeps every non-transparent part
   of the door in front of Samus; transparent pixels retain the sky, and the
   door sprite still supplies the animated metal frame.
   Broken blocks lose their tiles, so the background shows through. */
static void patch_map(u16 *buf, u16 x, u16 y, MapUpdateType type, u16 size)
{
    u16 i, d;
    const u16 *frame = occlusion_frames;
    for (d = occlusion_count; d; --d, frame += 2) {
        u16 dx = frame[0], dy = frame[1];
        if (type == ROW_UPDATE) {
            if ((dy && y < dy - 1) || y > dy + 8) continue;
            for (i = 0; i < 4; ++i) {
                u16 offset = dx + i - x;
                if (offset < size) buf[offset] |= TILE_ATTR_PRIORITY_MASK;
            }
        } else if (x >= dx && x < dx + 4) {
            u16 first = dy ? dy - 1 : dy;
            for (i = first; i <= dy + 8; ++i) {
                u16 offset = i - y;
                if (offset < size) buf[offset] |= TILE_ATTR_PRIORITY_MASK;
            }
        }
    }
    if (!occlusion_holes) return;
    for (d = 0; d < occlusion_room->block_count; ++d) {
        const MmRect *box;
        u16 first, last, cross;
        if (!occlusion_broken[d]) continue;
        box = &occlusion_room->blocks[d].box;
        if (type == ROW_UPDATE) { first = box->left >> 3; last = box->right >> 3; cross = box->top >> 3; i = box->bottom >> 3; }
        else { first = box->top >> 3; last = box->bottom >> 3; cross = box->left >> 3; i = box->right >> 3; }
        if (type == ROW_UPDATE ? y < cross || y >= i : x < cross || x >= i) continue;
        for (i = first; i < last; ++i) {
            u16 offset = i - (type == ROW_UPDATE ? x : y);
            if (offset < size) buf[offset] = 0;
        }
    }
}

/* What the SGDK's map loader does, at a third of its cost: two tiles at a time and nothing read again from the map.
   A line of the room comes in every 16 px of scrolling, all of it in a single frame. The metatiles of a block of
   128 px are bytes or words, as the room needs. */
typedef u32 __attribute__((may_alias)) TilePair;
static bool line_patched(const u8 *lines, u16 line)
{
    return occlusion_holes || (lines[line >> 3] >> (line & 7) & 1);
}

static void mark_lines(u8 *lines, u16 first, u16 last)
{
    for (; first <= last; ++first) lines[first >> 3] |= 1 << (first & 7);
}

static const u8 *map_block(const Map *map, u16 column, u16 row, u16 cell)
{
    u16 place = map->blockRowOffsets[row & map->hMask] + (column & map->wMask);
    u16 block = map_wide_blocks ? ((const u16 *)map->blockIndexes)[place] : ((const u8 *)map->blockIndexes)[place];
    return (const u8 *)map->blocks + ((((u32)block << 6) + cell) << map_wide_cells);
}

static void load_map_row(Map *map, u16 *row_1, u16 *row_2, u16 x, u16 y, u16 count)
{
    TilePair *to_1 = (TilePair *)row_1, *to_2 = (TilePair *)row_2;
    const u16 *tiles = map->metaTiles;
    const u32 base = (u32)map->baseTile << 16 | map->baseTile;
    const bool wide = map_wide_cells;
    u16 column = x >> 3, row = y >> 3, line = (y & 7) << 3, left = 8 - (x & 7), size = count << 1;
    const u8 *from = map_block(map, column, row, line + (x & 7));
    while (count) {
        u16 n = left < count ? left : count;
        count -= n;
        do {
            const TilePair *tile;
            u16 cell = *from++;
            if (wide) cell = (cell << 8 | *from++) & TILE_INDEX_MASK;
            tile = (const TilePair *)(tiles + (u16)(cell << 2));
            *to_1++ = *tile++ + base;
            *to_2++ = *tile + base;
        } while (--n);
        if (count) from = map_block(map, ++column, row, line);
        left = 8;
    }
    if (line_patched(patched_rows, y)) {
        patch_map(row_1, x << 1, y << 1, ROW_UPDATE, size);
        patch_map(row_2, x << 1, (y << 1) + 1, ROW_UPDATE, size);
    }
}

static void load_map_column(Map *map, u16 *column_1, u16 *column_2, u16 x, u16 y, u16 count)
{
    u16 *to_1 = column_1, *to_2 = column_2;
    const u16 *tiles = map->metaTiles;
    const u16 base = map->baseTile;
    const bool wide = map_wide_cells;
    u16 column = x >> 3, row = y >> 3, left = 8 - (y & 7), size = count << 1;
    const u8 *from = map_block(map, column, row, ((y & 7) << 3) + (x & 7));
    while (count) {
        u16 n = left < count ? left : count;
        count -= n;
        do {
            const u16 *tile;
            u16 cell = *from;
            if (wide) { cell = (cell << 8 | from[1]) & TILE_INDEX_MASK; from += 8; }
            from += 8;
            tile = tiles + (u16)(cell << 2);
            *to_1++ = *tile++ + base;
            *to_2++ = *tile++ + base;
            *to_1++ = *tile++ + base;
            *to_2++ = *tile + base;
        } while (--n);
        if (count) from = map_block(map, column, ++row, x & 7);
        left = 8;
    }
    if (line_patched(patched_columns, x)) {
        patch_map(column_1, x << 1, y << 1, COLUMN_UPDATE, size);
        patch_map(column_2, (x << 1) + 1, y << 1, COLUMN_UPDATE, size);
    }
}

/* Clears a block that has just broken from the part of the plane MAP keeps loaded (21x16 metatiles from
   the last scroll position); patch_map takes care of what scrolls in later. */
static void erase_block(Game *g, const MmRect *box)
{
    u16 left = g->foreground->lastXT * 2, top = g->foreground->lastYT * 2, x, y;
    u16 wide = VDP_getPlaneWidth() - 1, tall = VDP_getPlaneHeight() - 1;
    SYS_disableInts();
    for (y = box->top >> 3; y < box->bottom >> 3; ++y)
        for (x = box->left >> 3; x < box->right >> 3; ++x)
            if ((u16)(x - left) < 42 && (u16)(y - top) < 32) VDP_setTileMapXY(BG_A, 0, x & wide, y & tall);
    SYS_enableInts();
}

/* A blast breaks every block it touches; a shot, only the first one in its way. */
static bool hit_blocks(Game *g, MmRect box, int shot)
{
    int i = -1;
    bool broke = FALSE;
    while ((i = mm_block_hit(g->room->blocks, g->room->block_count, g->broken_blocks, i + 1, box, shot)) >= 0) {
        occlusion_holes = TRUE;
        erase_block(g, &g->room->blocks[i].box);
        g->sounds |= MM_SOUND_BLOCK;
        broke = TRUE;
        if (shot != MM_SHOT_BOMB) break;
    }
    return broke;
}

static bool load_room_maps(Game *g)
{
    u16 tile = TILE_USER_INDEX, i;
    if (!game_room_fits_vram(g->room)) return FALSE;
    VDP_loadTileSet(g->room->tileset_fg, tile, CPU);
    g->foreground = MAP_create(g->room->map_fg, BG_A, TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, tile));
    occlusion_room = g->room;
    occlusion_broken = g->broken_blocks;
    occlusion_count = 0;
    memset(patched_rows, 0, sizeof patched_rows);
    memset(patched_columns, 0, sizeof patched_columns);
    for (i = 0; i < g->room->door_count && i < MM_ROOM_MAX_DOORS; ++i) {
        const RoomDoorDef *door = &g->room->doors[i];
        if (door->facing != ROOM_DOOR_FACING_RIGHT && door->facing != ROOM_DOOR_FACING_LEFT) continue;
        occlusion_frames[occlusion_count * 2] = (u16)door->position.x >> 3;
        occlusion_frames[occlusion_count * 2 + 1] = (u16)door->position.y >> 3;
        mark_lines(patched_columns, occlusion_frames[occlusion_count * 2] >> 1, (occlusion_frames[occlusion_count * 2] + 3) >> 1);
        mark_lines(patched_rows, door->position.y < 8 ? 0 : (occlusion_frames[occlusion_count * 2 + 1] - 1) >> 1,
                   (occlusion_frames[occlusion_count * 2 + 1] + 8) >> 1);
        ++occlusion_count;
    }
    if (g->foreground) {
        map_wide_cells = g->room->map_fg->numMetaTile > 256;
        map_wide_blocks = g->room->map_fg->numBlock > 256;
        g->foreground->prepareMapDataRowCB = load_map_row;
        g->foreground->prepareMapDataColumnCB = load_map_column;
    }
    tile += g->room->tileset_fg->numTile;
    VDP_loadTileSet(g->room->tileset_bg, tile, CPU);
    mellow_tile = 0;
    if (room_has_mellows(g->room)) {
        mellow_tile = TILE_USER_INDEX + game_room_tiles() - MELLOW_TILES;
        for (i = 0; i < MELLOW_TILES / 4; ++i) {
            const TileSet *set = mellow_sprite.animations[0]->frames[i]->tileset;
            VDP_loadTileData(set->tiles, mellow_tile + i * 4, set->numTile, CPU);
        }
    }
    beam_tile = TILE_USER_INDEX + game_room_tiles() - 2 * BEAM_TILES;
    beam_shown = beam_coming = -1;
    if (g->torizo.state != MM_TORIZO_ABSENT) {
        torizo_tile = TILE_USER_INDEX + game_room_tiles() - MM_TORIZO_TILES;
        VDP_loadTileSet(&torizo_tiles, torizo_tile, CPU);
    }
    if (stormy(g->room)) {
        VDP_loadTileSet(&rain_tiles, tile + g->room->tileset_bg->numTile, CPU);
        start_rain(g);
    }
    /* Each line of a sky, or of the water, scrolls on its own. */
    VDP_setScrollingMode(g->room->sky ? HSCROLL_LINE : HSCROLL_PLANE, VSCROLL_PLANE);
    g->sky_row = -1;
    memset(g->sky_drift, 0, sizeof g->sky_drift);
    g->lightning = g->wave_ticks = g->wave_phase = 0;
    if (!g->room->sky) g->background = MAP_create(g->room->map_bg, BG_B, TILE_ATTR_FULL(PAL1, FALSE, FALSE, FALSE, tile));
    return g->foreground && (g->room->sky || g->background);
}

static void release_room_sprites(Game *g)
{
    u16 i;
    for (i = 0; i < MM_ROOM_MAX_DOORS; ++i) {
        if (g->door_sprites[i]) SPR_releaseSprite(g->door_sprites[i]);
        g->door_sprites[i] = NULL;
    }
    if (g->platform_sprite) SPR_releaseSprite(g->platform_sprite);
    g->platform_sprite = NULL;
    for (i = 0; i < MM_FACE_MAX; ++i) {
        if (g->face_sprites[i]) SPR_releaseSprite(g->face_sprites[i]);
        if (g->glow_sprites[i]) SPR_releaseSprite(g->glow_sprites[i]);
        g->face_sprites[i] = g->glow_sprites[i] = NULL;
    }
    for (i = 0; i < 2; ++i) {
        if (g->eye_sprites[i]) SPR_releaseSprite(g->eye_sprites[i]);
        g->eye_sprites[i] = NULL;
    }
    if (g->eye_beam) SPR_releaseSprite(g->eye_beam);
    if (g->hatch_sprite) SPR_releaseSprite(g->hatch_sprite);
    g->eye_beam = g->hatch_sprite = NULL;
    for (i = 0; i < MM_ENEMY_MAX; ++i) {
        if (g->enemy_sprites[i]) SPR_releaseSprite(g->enemy_sprites[i]);
        g->enemy_sprites[i] = NULL;
    }
    for (i = 0; i < MAW_ROOM_MAX * MAW_PARTS; ++i) {
        if (g->maw_sprites[i]) SPR_releaseSprite(g->maw_sprites[i]);
        g->maw_sprites[i] = NULL;
    }
    for (i = 0; i < KIHUNTER_ROOM_MAX; ++i) {
        if (g->wing_sprites[i]) SPR_releaseSprite(g->wing_sprites[i]);
        g->wing_sprites[i] = NULL;
    }
    for (i = 0; i < MM_FIREBALL_MAX; ++i) {
        if (g->fireball_sprites[i]) SPR_releaseSprite(g->fireball_sprites[i]);
        g->fireball_sprites[i] = NULL;
    }
    for (i = 0; i < MM_ROOM_MAX_ITEMS; ++i) {
        if (g->item_sprites[i]) SPR_releaseSprite(g->item_sprites[i]);
        g->item_sprites[i] = NULL;
    }
    for (i = 0; i < MM_DROP_MAX; ++i) {
        if (g->drop_sprites[i]) SPR_releaseSprite(g->drop_sprites[i]);
        g->drop_sprites[i] = NULL;
    }
    for (i = 0; i < MM_EFFECT_MAX; ++i) {
        if (g->effect_sprites[i]) SPR_releaseSprite(g->effect_sprites[i]);
        g->effect_sprites[i] = NULL;
    }
}

/* Sprites the room needs: its doors (32 tiles each, so only as many as it has) and items.
   Enemies, drops and effects get theirs in render(). Returns FALSE when a door or an item does not fit. */
static bool create_room_sprites(Game *g)
{
    u16 i;
    bool complete = TRUE;
    for (i = 0; i < MM_ROOM_MAX_DOORS; ++i) {
        Sprite *door = NULL;
        if (i < g->door_lock_count) {
            u8 facing = g->room->doors[i].facing;
            bool sideways = facing == ROOM_DOOR_FACING_UP || facing == ROOM_DOOR_FACING_DOWN;
            door = SPR_addSprite(sideways ? &door_cap_vertical :
                                 g->lock_colors[i] != ROOM_DOOR_BLUE && lock_entry(g) == 16 + LOCK_COLOR ? &door_cap_lock : &door_cap, 0, 0, TILE_ATTR(PAL1, FALSE, FALSE, FALSE));
            if (!door) complete = FALSE;
            else {
                /* The non-destructible metal frame occludes Samus in the doorway. */
                SPR_setAlwaysOnTop(door);
                SPR_setVisibility(door, HIDDEN);
            }
        }
        g->door_sprites[i] = door;
    }
    for (i = 0; i < MM_ROOM_MAX_ITEMS; ++i) {
        const MmItem *item = &g->room->items[i];
        Sprite *sprite = NULL;
        if (i < g->room->item_count && !mm_item_collected(&g->progress, item->flag)) {
            sprite = SPR_addSprite(&items_sprite, 0, 0, TILE_ATTR(item_palettes[item->kind], FALSE, FALSE, FALSE));
            if (!sprite) complete = FALSE; /* An item that cannot be seen must not be lost. */
            else {
                SPR_setAnim(sprite, item->kind);
                SPR_setAutoAnimation(sprite, FALSE);
                SPR_setDepth(sprite, SPR_MAX_DEPTH);
            }
        }
        g->item_sprites[i] = sprite;
    }
    g->platform_sprite = NULL;
    if (g->room->elevator) {
        g->platform_sprite = SPR_addSprite(&elevator_sprite, 0, 0, TILE_ATTR(PAL1, FALSE, FALSE, FALSE));
        if (!g->platform_sprite) complete = FALSE;
        else {
            SPR_setAutoAnimation(g->platform_sprite, FALSE);
            SPR_setDepth(g->platform_sprite, SPR_MAX_DEPTH);
        }
    }
    for (i = 0; i < MM_ENEMY_MAX; ++i) g->enemy_sprites[i] = NULL;
    for (i = 0; i < MM_FIREBALL_MAX; ++i) g->fireball_sprites[i] = NULL;
    memset(g->maw_sprites, 0, sizeof g->maw_sprites);
    memset(g->wing_sprites, 0, sizeof g->wing_sprites);
    memset(g->face_sprites, 0, sizeof g->face_sprites);
    memset(g->glow_sprites, 0, sizeof g->glow_sprites);
    memset(g->eye_sprites, 0, sizeof g->eye_sprites);
    g->eye_beam = g->hatch_sprite = NULL;
    for (i = 0; i < MM_DROP_MAX; ++i) g->drop_sprites[i] = NULL;
    for (i = 0; i < MM_EFFECT_MAX; ++i) g->effect_sprites[i] = NULL;
    return complete;
}

/* As the states of the rooms say in the original. The lift down to Brinstar changes once she has the Morph Ball and
   missiles, and the room of the Bomb Torizo has the music of the boss from the bombs to its end. */
static u16 room_music(const Game *g)
{
    switch (g->room_index) {
    case ROOM_BRINSTAR_1: case ROOM_BRINSTAR_2: case ROOM_BRINSTAR_3: return MUSIC_BRINSTAR;
    case ROOM_CRATERIA_18:
        return g->progress.abilities & 1 << MM_ITEM_MORPH_BALL && g->weapon.missiles_max ? MUSIC_CAVE : MUSIC_CRATERIA;
    case TORIZO_ROOM:
        return g->torizo.state > MM_TORIZO_STATUE && g->torizo.state <= MM_TORIZO_GONE ? MUSIC_BOSS : MUSIC_CAVE;
    default: return MUSIC_CRATERIA;
    }
}

static void start_music(Game *g)
{
    g->music = room_music(g);
    music_play(g->music);
    g->music_looping = !musics[g->music].opening;
    g->music_start = g->frame;
}

/* Samus goes down behind the ship, that is part of the room's plane: the cells around the hatch take priority over the sprites. */
static void ship_in_front(bool front)
{
    vu32 *control = (vu32 *)VDP_CTRL_PORT;
    vu16 *data = (vu16 *)VDP_DATA_PORT;
    u16 x, y, wide = VDP_getPlaneWidth() - 1, tall = VDP_getPlaneHeight() - 1;
    SYS_disableInts();
    VDP_setAutoInc(2);
    for (y = 1104 / 8; y < 1168 / 8; ++y) for (x = 1128 / 8; x < 1184 / 8; ++x) {
        u16 at = VDP_getBGAAddress() + (((y & tall) * (wide + 1) + (x & wide)) << 1), cell;
        *control = VDP_READ_VRAM_ADDR((u32)at);
        cell = *data & ~TILE_ATTR_PRIORITY_MASK;
        *control = VDP_WRITE_VRAM_ADDR((u32)at);
        *data = front ? cell | TILE_ATTR_PRIORITY_MASK : cell;
    }
    SYS_enableInts();
}

/* Samus still, on the hatch. */
static void stand_on_ship(Game *g)
{
    bool facing_left = g->player.facing_left;
    mm_samus_init(&g->player, stations[MM_STATION_SHIP].x - 20, stations[MM_STATION_SHIP].y);
    mm_progress_apply(&g->progress, &g->player, &g->weapon);
    g->player.grounded = 1;
    g->player.facing_left = facing_left;
    g->front = TRUE;
}

/* land: a new game, with Samus still in the ship. */
static bool start(Game *g, u16 room_index, const MmSave *save, bool land)
{
    int i, x, y;
    bool doors_ready, maps_ready;
    const room_def *room = room_get(room_index);
    if (!room || room->door_count > MM_ROOM_MAX_DOORS) return FALSE;
    g->input.previous = 0; g->area = MM_MAP_CRATERIA; g->pal_phase = 0; g->frame = g->seconds = 0; g->over = FALSE;
    g->door_prompt = NULL; g->door_prompt_ticks = 0;
    g->music_looping = g->spin_silenced = FALSE; g->sounds = 0;
    g->item_message = NULL; g->item_message_ticks = 0;
    g->item_pause = 0; g->alarm = FALSE;
    mm_progress_init(&g->progress);
    memset(g->explored, 0, sizeof g->explored);
    mm_health_init(&g->health);
    mm_weapon_init(&g->weapon);
    g->weapon.missiles = g->weapon.missiles_max = 0; /* A new game starts with the beam alone. */
#if MM_TEST_ITEMS
    g->progress.abilities = 1 << MM_ITEM_MORPH_BALL | 1 << MM_ITEM_BOMBS;
    g->weapon.missiles = g->weapon.missiles_max = 10;
#endif
    x = room->player_initial_pos.x; y = room->player_initial_pos.y;
    if (save) {
        g->progress = save->progress;
        memcpy(g->explored, save->explored, sizeof g->explored);
        g->seconds = save->seconds;
        g->health.energy_max = save->energy_max; g->health.energy = save->energy;
        g->weapon.missiles_max = save->missiles_max; g->weapon.missiles = save->missiles;
        g->weapon.supers_max = save->supers_max; g->weapon.supers = save->supers;
        x = stations[save->station].x - 20; y = stations[save->station].y;
    }
    enter_room(g, room, room_index, x, y, -1);
    SYS_disableInts();
    VDP_setScreenWidth256();
    VDP_setScreenHeight224();
    VDP_setWindowVPos(FALSE, MM_HUD_ROWS);
    VDP_setTextPlane(WINDOW);
    VDP_setTextPalette(PAL0);
    VDP_setTextPriority(TRUE);
    JOY_init();
    SPR_init();
    /* The status bar's tiles sit just below the sprite tiles; rooms load from the bottom up. */
    g->hud_tile = TILE_USER_INDEX + game_room_tiles();
    VDP_loadTileSet(&hud_tiles, g->hud_tile, CPU);
    VDP_loadFont(&hud_font, CPU);
    PAL_setPalette(PAL0, g->room->palette_fg->data, CPU);
    PAL_setPalette(PAL1, g->room->palette_bg->data, CPU);
    maps_ready = load_room_maps(g);
    g->suit_colors = suit_colors(g);
    PAL_setPalette(PAL2, g->suit_colors, CPU);
    doors_ready = create_room_sprites(g);
    /* Explicit depths keep the complete door frame in front of Samus and shots. */
    g->sprite = SPR_addSprite(&player_sprite, 0, 0, TILE_ATTR(PAL2, FALSE, FALSE, FALSE));
    if (g->sprite) SPR_setDepth(g->sprite, SPR_MAX_DEPTH - 1);
    if (!maps_ready || !g->sprite || !doors_ready) {
        release_room_sprites(g);
        if (g->foreground) MEM_free(g->foreground);
        if (g->background) MEM_free(g->background);
        if (g->sprite) SPR_releaseSprite(g->sprite);
        SYS_enableInts();
        return FALSE;
    }
    g->shot_colors = shot_colors(g);
    PAL_setPalette(PAL3, g->shot_colors, CPU);
    beam_definition = beam_sprite;
    ice_definition = beam_ice_sprite;
    ice_definition.maxNumTile = beam_definition.maxNumTile = beam_impact_sprite.maxNumTile;
    for (i = 0; i < MM_BEAM_COUNT; ++i) {
        /* Reserve the larger impact up front; changing definition then needs no larger block. */
        g->beam_sprites[i] = SPR_addSprite(&beam_impact_sprite, 0, 0, TILE_ATTR(PAL3, FALSE, FALSE, FALSE));
        if (!g->beam_sprites[i]) {
            while (i > 0) SPR_releaseSprite(g->beam_sprites[--i]);
            SPR_releaseSprite(g->sprite);
            release_room_sprites(g);
            MEM_free(g->foreground); if (g->background) MEM_free(g->background);
            SYS_enableInts();
            return FALSE;
        }
        SPR_setDepth(g->beam_sprites[i], SPR_MAX_DEPTH - 2);
        SPR_setVisibility(g->beam_sprites[i], HIDDEN);
    }
    g->charge_sprite = SPR_addSprite(&beam_impact_sprite, 0, 0, TILE_ATTR(PAL3, FALSE, FALSE, FALSE));
    if (!g->charge_sprite) {
        for (i = 0; i < MM_BEAM_COUNT; ++i) SPR_releaseSprite(g->beam_sprites[i]);
        SPR_releaseSprite(g->sprite);
        release_room_sprites(g);
        MEM_free(g->foreground); if (g->background) MEM_free(g->background);
        SYS_enableInts();
        return FALSE;
    }
    SPR_setDepth(g->charge_sprite, SPR_MAX_DEPTH - 2);
    SPR_setVisibility(g->charge_sprite, HIDDEN);
    bomb_definition = bomb_sprite;
    bomb_definition.maxNumTile = bomb_blast_sprite.maxNumTile;
    for (i = 0; i < MM_BOMB_MAX; ++i) {
        g->bomb_sprites[i] = SPR_addSprite(&bomb_blast_sprite, 0, 0, TILE_ATTR(PAL2, FALSE, FALSE, FALSE));
        if (!g->bomb_sprites[i]) {
            while (i > 0) SPR_releaseSprite(g->bomb_sprites[--i]);
            SPR_releaseSprite(g->charge_sprite);
            for (i = 0; i < MM_BEAM_COUNT; ++i) SPR_releaseSprite(g->beam_sprites[i]);
            SPR_releaseSprite(g->sprite);
            release_room_sprites(g);
            MEM_free(g->foreground); if (g->background) MEM_free(g->background);
            SYS_enableInts();
            return FALSE;
        }
        SPR_setDepth(g->bomb_sprites[i], SPR_MAX_DEPTH - 2);
        SPR_setVisibility(g->bomb_sprites[i], HIDDEN);
    }
    SYS_enableInts();
    if (room->water) water_open(room->palette_fg->data, FALSE);
    draw_hud(g, TRUE);
    draw_map(g, TRUE);
    draw_message(g, NULL);
#if MM_DEBUG_OVERLAY
    /* Window plane stays put while plane A scrolls, so the overlay does not move. */
    VDP_setWindowVPos(FALSE, OVERLAY_ROWS);
    VDP_setTextPlane(WINDOW);
#endif
    start_music(g);
    if (land) { stand_on_ship(g); mm_ship_arrive(&g->ship); }
    else if (save) g->front = TRUE;
    render(g);
    SYS_doVBlankProcess();
    if (land) ship_in_front(TRUE);
    return TRUE;
}

bool game_init(Game *g, u16 room_index) { return start(g, room_index, NULL, FALSE); }

bool game_new(Game *g) { return start(g, stations[MM_STATION_SHIP].room, NULL, TRUE); }

bool game_continue(Game *g, const MmSave *save) { return start(g, stations[save->station].room, save, FALSE); }

void game_pause(Game *g)
{
    XGM2_stopPCM(SOUND_PCM_CH2);
    XGM2_stopPCM(SOUND_PCM_CH3);
    g->spin_silenced = g->player.spin_jumping; /* Its loop comes back by itself, and so does the alarm. */
    g->alarm = FALSE;
}

void game_resume(Game *g, u16 *colors, u16 tiles)
{
    /* The room's foreground is not compressed, so its first tiles can come back alone; a small one brings the
       background too. */
    u16 count = g->room->tileset_fg->numTile;
    SYS_disableInts();
    if (tiles > count) {
        VDP_loadTileSet(g->room->tileset_bg, TILE_USER_INDEX + count, CPU);
        tiles = count;
    }
    VDP_loadTileData(g->room->tileset_fg->tiles, TILE_USER_INDEX, tiles, CPU);
    VDP_setTextPalette(PAL0);
    SYS_enableInts();
    mm_progress_apply(&g->progress, &g->player, &g->weapon);
    g->suit_colors = suit_colors(g);
    g->shot_colors = shot_colors(g);
    memcpy(&colors[32], g->suit_colors, 16 * sizeof(u16));
    memcpy(&colors[48], g->shot_colors, 16 * sizeof(u16));
    draw_message(g, NULL); /* Also gives the window its height back. */
    g->door_prompt = NULL;
}

void game_end(Game *g)
{
    fade_out(ROOM_FADE_FRAMES);
    XGM2_stopPCM(SOUND_PCM_CH1);
    game_close(g);
}

void game_close(Game *g)
{
    XGM2_stopPCM(SOUND_PCM_CH2);
    XGM2_stopPCM(SOUND_PCM_CH3);
    MAP_release(g->foreground);
    if (g->background) MAP_release(g->background);
    g->foreground = g->background = NULL;
    SPR_end();
    water_close();
    VDP_setScrollingMode(HSCROLL_PLANE, VSCROLL_PLANE);
    SYS_doVBlankProcess(); /* Sends the empty sprite list. */
}

/* The door of the destination room paired with from_door of the room being left: the original
   leaves the door behind Samus open, so she can walk straight back. */
static int arrival_door(u16 from_room, int from_door, u16 to_room)
{
    const room_def *from = room_get(from_room), *to = room_get(to_room);
    int from_node = mm_world_node_of_room(world_nodes, WORLD_NODE_COUNT, from_room);
    int to_node = mm_world_node_of_room(world_nodes, WORLD_NODE_COUNT, to_room);
    int link, peer, i;
    if (!from || !to || from_door < 0 || from_door >= from->door_count ||
        from->doors[from_door].link == ROOM_NO_LINK || from_node < 0 || to_node < 0 ||
        from_node >= WORLD_NODE_COUNT || to_node >= WORLD_NODE_COUNT) return -1;
    link = from->doors[from_door].link;
    if (link >= world_nodes[from_node].door_count) return -1;
    peer = world_nodes[from_node].doors[link].peer;
    if (peer < 0 || peer >= world_nodes[to_node].door_count) return -1;
    for (i = 0; i < to->door_count; ++i) if (to->doors[i].link == (u16)peer) return i;
    return -1;
}

/* Samus still, on the platform. */
static void stand_on_platform(Game *g)
{
    bool facing_left = g->player.facing_left;
    mm_samus_init(&g->player, g->room->elevator->x - 20, mm_pixel(g->platform_y) - SAMUS_FEET);
    mm_progress_apply(&g->progress, &g->player, &g->weapon);
    g->player.grounded = 1;
    g->player.facing_left = facing_left;
    g->front = TRUE;
}

/* Down or up, towards where the platform goes, by whoever stands on it. */
static bool ride_starts(const Game *g, const MmInput *input)
{
    const RoomElevator *way = g->room->elevator;
    int away;
    if (!way || !(way->away > way->y ? input->down_pressed : input->up_pressed)) return FALSE;
    if (!g->player.grounded || g->player.ball || g->player.crouching || g->player.stun || g->health.dead) return FALSE;
    away = mm_pixel(g->player.x) + 20 - way->x;
    return away >= -PLATFORM_HALF && away <= PLATFORM_HALF && mm_pixel(g->player.y) + g->player.hitbox.bottom == way->y;
}

/* A tick on the platform: nothing else moves, as these rooms have no enemies. */
static void tick_ride(Game *g)
{
    int goal = (g->ride == MM_RIDE_LEAVING ? g->room->elevator->away : g->room->elevator->y) * MM_UNIT;
    int left = goal - g->platform_y;
    if (left > MM_RIDE_SPEED) left = MM_RIDE_SPEED;
    if (left < -MM_RIDE_SPEED) left = -MM_RIDE_SPEED;
    g->platform_y += left;
    stand_on_platform(g);
    if (g->ride == MM_RIDE_ARRIVING && g->platform_y == goal) {
        g->ride = MM_RIDE_NONE;
        XGM2_stopPCM(SOUND_PCM_CH3);
    } else if (!(g->frame & 15) && !XGM2_isPlayingPCM(SOUND_PCM_CH3_MSK)) /* The pause stops it too. */
        XGM2_playPCMEx(elevator_sfx, sizeof(elevator_sfx), SOUND_PCM_CH3, 13, FALSE, TRUE);
}

/* The room changes once she is off the picture. */
static bool ride_leaves(const Game *g)
{
    int feet = mm_pixel(g->platform_y);
    return g->ride == MM_RIDE_LEAVING && (feet == g->room->elevator->away || feet - SAMUS_FEET > g->camera.y + VIEW_HEIGHT ||
                                          feet < g->camera.y + MM_HUD_ROWS * 8);
}

bool game_change_room(Game *g, u16 room_index, Vect2D_s16 spawn, int from_door)
{
    const room_def *room = room_get(room_index);
    bool facing_left = g->player.facing_left, ball = g->player.ball && from_door >= 0, loaded;
    static MmBody body; /* Too big for the stack. */
    const RoomDoorDef *left = from_door >= 0 && from_door < g->room->door_count ? &g->room->doors[from_door] : NULL;
    u16 colors[64], i;
    int open_door;
    if (!room || room->door_count > MM_ROOM_MAX_DOORS || !game_room_fits_vram(room))
        return FALSE; /* Refused before touching the current room. */
    open_door = arrival_door(g->room_index, from_door, room_index);
    /* The picture goes black before anything in VRAM changes, so the swap is never seen. */
    fade_out(ROOM_FADE_FRAMES);
    water_close();
    for (i = 0; i < MM_BEAM_COUNT; ++i) SPR_setVisibility(g->beam_sprites[i], HIDDEN);
    for (i = 0; i < MM_BOMB_MAX; ++i) SPR_setVisibility(g->bomb_sprites[i], HIDDEN);
    SPR_setVisibility(g->charge_sprite, HIDDEN);
    release_room_sprites(g);
    MAP_release(g->foreground);
    if (g->background) MAP_release(g->background);
    g->foreground = g->background = NULL;
    SYS_disableInts();
    /* Through a floor or a ceiling the jump or the fall goes on, at the same place of the opening. */
    if (left && left->facing != ROOM_DOOR_FACING_UP && left->facing != ROOM_DOOR_FACING_DOWN) left = NULL;
    if (left) {
        body = g->player;
        body.x += (spawn.x - left->position.x - (MM_DOOR_LENGTH / 2 - 20)) * MM_UNIT; /* Her centre is at 20. */
        body.y = spawn.y * MM_UNIT;
    }
    enter_room(g, room, room_index, spawn.x, spawn.y, open_door);
    g->player.facing_left = facing_left;
    if (left) g->player = body;
    else if (ball) { /* A ball rolls through the door as a ball; both boxes share the feet. */
        g->player.ball = 1;
        g->player.hitbox = mm_samus_boxes[MM_BOX_BALL];
        g->player.pose = MM_POSE_BALL;
        g->player.state = MM_STATE_BALL;
    }
    if (from_door == MM_FROM_ELEVATOR && room->elevator) {
        g->ride = MM_RIDE_ARRIVING;
        g->platform_y = room->elevator->away * MM_UNIT;
        stand_on_platform(g);
    }
    /* Ammo and the selected weapon cross the door: PAL3 must fade in with the same sheet. */
    g->shot_colors = shot_colors(g);
    loaded = load_room_maps(g);
    if (loaded) loaded = create_room_sprites(g);
    SYS_enableInts();
    if (!loaded) return FALSE;
    if (room->water) water_open(room->palette_fg->data, TRUE);
    render(g);
    SYS_doVBlankProcess(); /* Flushes the first full redraw of both planes while still black. */
    memcpy(&colors[0], room->palette_fg->data, 16 * sizeof(u16));
    memcpy(&colors[16], room->palette_bg->data, 16 * sizeof(u16));
    memcpy(&colors[32], g->suit_colors, 16 * sizeof(u16));
    memcpy(&colors[48], g->shot_colors, 16 * sizeof(u16));
    if (g->locked) {
        g->lock_shown = lock_look(g);
        memcpy(&colors[lock_entry(g)], g->lock_shown, DOOR_COLORS * sizeof(u16));
    }
    fade_in(colors, ROOM_FADE_FRAMES);
    return TRUE;
}

/* The connected, open door Samus is pushing into, if any; -1 otherwise. */
#define DOOR_NEAR 128
static int door_touched(const Game *g)
{
    int x = mm_pixel(g->player.x), y = mm_pixel(g->player.y);
    MmRect body = {x + g->player.hitbox.left, y + g->player.hitbox.top,
                   x + g->player.hitbox.right, y + g->player.hitbox.bottom};
    u16 i;
    const RoomDoorDef *door = g->room->doors;
    for (i = 0; i < g->room->door_count; ++i, ++door) {
        s16 dx = door->position.x - x, dy = door->position.y - y;
        if (dx < -DOOR_NEAR || dx > DOOR_NEAR || dy < -DOOR_NEAR || dy > DOOR_NEAR) continue; /* Nearly all of them. */
        if (door->target_room != ROOM_NO_CONNECTION && g->door_locks[i].state == MM_DOOR_OPEN &&
            mm_door_touched(body, door->position.x, door->position.y, door->facing)) return i;
    }
    return -1;
}

/* Whether the hit opens a door. */
static bool hit_door(Game *g, int door, int shot)
{
    if (door < 0 || g->sealed || !mm_lock_hit(&g->door_locks[door], g->lock_colors[door], shot)) return FALSE;
    g->progress.doors |= door_flag(g->room_index, door); /* The next time it takes any shot. */
    return TRUE;
}

/* A shot that stopped on a door cap is its hit: blue opens with anything, red takes missiles
   (MM_RED_DOOR_HITS of them) or a super, green supers only; other shots are turned away. The
   impact is fresh only on the tick it lands. */
static void door_shots(Game *g)
{
    int i;
    for (i = 0; i < MM_BEAM_COUNT; ++i) {
        MmBeam *beam = &g->weapon.beams[i];
        MmRect shot;
        int door, x = beam->impact_x, y = beam->impact_y;
        /* No wall stops the wave: it is checked all along its flight. */
        bool wave = beam->active && (beam->beam & MM_BEAM_WAVE);
        if (!wave && beam->impact_ticks != MM_IMPACT_TICKS) continue;
        if (wave) mm_beam_point(beam, &x, &y);
        shot = (MmRect){x - MM_BEAM_RADIUS, y - MM_BEAM_RADIUS, x + MM_BEAM_RADIUS, y + MM_BEAM_RADIUS};
        door = mm_lock_shot(g->door_locks, g->door_caps, g->door_lock_count, shot);
        if (hit_door(g, door, beam->kind))
            g->sounds |= MM_SOUND_DOOR;
        if ((door >= 0 || hit_blocks(g, shot, beam->kind)) && wave) {
            beam->active = 0;
            beam->impact_ticks = MM_IMPACT_TICKS - 1;
            beam->impact_x = x; beam->impact_y = y;
        }
    }
}

#define SCREW_REACH 5 /* A little more than the fastest move of a spin in a tick. */
#define SCREW_DAMAGE 2000 /* Public disassembly; not measured. */

static void hurt_enemy(Game *g, MmEnemy *e, MmRect box, int damage, bool ice)
{
    int slot;
    if (!mm_enemy_hurt(e, damage, ice)) { g->sounds |= MM_SOUND_ENEMY_HURT; return; }
    if (e->kind == MM_ENEMY_SKREE) mm_skree_chips(&g->enemies, e);
    slot = mm_effect_add(&g->effects, e->kind == MM_ENEMY_MAW || e->kind == MM_ENEMY_ALCOON ? MM_EFFECT_BIG_DEATH : MM_EFFECT_DEATH,
                  (box.left + box.right) >> 1, (box.top + box.bottom) >> 1, e->kind);
    if (e->kind == MM_ENEMY_ZEBBO) {
        if (slot < 0) mm_zebbo_respawn(e);
        else g->effects.effects[slot].respawn = e - g->enemies.enemies;
    }
}

/* The original's generator, the same the enemies use. */
static u16 next_random(Game *g)
{
    return g->enemies.random = (g->enemies.random * 5 + 0x11) & 0xFFFF;
}

/* Smoke behind the missiles, their explosions and the ones of the enemies, which end in a drop. */
static void tick_effects(Game *g)
{
    u16 i, ended;
    for (i = 0; i < MM_BEAM_COUNT; ++i) {
        const MmBeam *shot = &g->weapon.beams[i];
        if (shot->kind == MM_SHOT_BEAM) continue;
        if (shot->active && (shot->age & 3) == 3)
            mm_effect_add(&g->effects, MM_EFFECT_SMOKE, mm_pixel(shot->x), mm_pixel(shot->y), 0);
        if (!shot->active && shot->impact_ticks == MM_IMPACT_TICKS - 1) { /* Door hits and enemy hits have it by now. */
            bool super = shot->kind == MM_SHOT_SUPER;
            mm_effect_add(&g->effects, super ? MM_EFFECT_SUPER_EXPLOSION : MM_EFFECT_EXPLOSION, shot->impact_x, shot->impact_y, 0);
            if (super) g->shake = SUPER_SHAKE_TICKS;
            g->sounds |= MM_SOUND_BLAST;
        }
    }
    if (!g->effects.live) return;
    ended = mm_effects_tick(&g->effects);
    /* Read finished deaths before a big explosion can reuse their slots. */
    if (ended) for (i = 0; i < MM_EFFECT_MAX; ++i) if (ended >> i & 1) {
        const MmEffect *effect = &g->effects.effects[i];
        int kind = mm_drop_roll(&g->drops, effect->enemy, next_random(g), &g->health, &g->weapon);
        int slot = kind == MM_DROP_NOTHING ? -1 : mm_drop_spawn(&g->drops, kind, effect->x, effect->y);
        if (effect->respawn >= 0) {
            if (slot < 0) mm_zebbo_respawn(&g->enemies.enemies[effect->respawn]);
            else g->drops.drops[slot].respawn = effect->respawn;
        }
    }
    for (i = 0; i < MM_EFFECT_MAX; ++i) {
        const MmEffect *effect = &g->effects.effects[i];
        s16 x = effect->x, y = effect->y;
        if (effect->kind == MM_EFFECT_DEATH && effect->age == MM_DEATH_SOUND_AGE) g->sounds |= MM_SOUND_ENEMY_DEATH;
        if (effect->kind == MM_EFFECT_BIG_DEATH && (effect->age & (MM_BIG_DEATH_STEP - 1)) == 1) {
            u16 random = next_random(g);
            mm_effect_add(&g->effects, MM_EFFECT_EXPLOSION, x + (random & 31) - 16, y + (random >> 8 & 31) - 16, 0);
            g->sounds |= MM_SOUND_BLAST;
        }
    }
}

/* Whether an enemy's hitbox overlaps a box, a side at a time: most of them are out on the first one. */
static inline bool enemy_touches(const MmEnemy *e, const MmRect *box)
{
    s16 x = mm_pixel(e->x), y;
    if ((s16)(x + e->hitbox.left) >= box->right || (s16)(x + e->hitbox.right) <= box->left) return FALSE;
    y = mm_pixel(e->y) + e->sink;
    return (s16)(y + e->hitbox.top) < box->bottom && (s16)(y + e->hitbox.bottom) > box->top;
}

/* Contact damage: the first active enemy touching Samus hurts her (invulnerability and the
   knockback live in mm_health_hit). */
static void enemy_contact(Game *g)
{
    bool screw = screw_attacking(g);
    int x = mm_pixel(g->player.x), y = mm_pixel(g->player.y), i;
    MmEnemy *e;
    MmRect body = {x + g->player.hitbox.left, y + g->player.hitbox.top,
                   x + g->player.hitbox.right, y + g->player.hitbox.bottom};
    if (screw) { /* It also cuts through what a bomb breaks, before the wall stops her. */
        MmRect reach = {body.left - SCREW_REACH, body.top - SCREW_REACH, body.right + SCREW_REACH, body.bottom + SCREW_REACH};
        hit_blocks(g, reach, MM_SHOT_BOMB);
    }
    if (g->health.dead || (g->health.invulnerable > 0 && !screw)) return;
    for (i = 0; i < g->enemies.awake_count; ++i) {
        MmRect r;
        e = g->enemies.awake[i];
        if (!e->active || !e->awake || (!screw && (e->frozen || e->damage <= 0)) || !enemy_touches(e, &body)) continue;
        r = mm_enemy_rect(e);
        if (screw) { hurt_enemy(g, e, r, SCREW_DAMAGE, FALSE); continue; }
        if (mm_health_hit(&g->health, &g->player, mm_damage_taken(&g->progress, e->damage), (r.left + r.right) < (body.left + body.right)))
            g->sounds |= MM_SOUND_HURT;
        return;
    }
    if (!g->enemies.flying) return;
    for (i = 0; i < MM_FIREBALL_MAX; ++i) {
        MmFireball *f = &g->enemies.fireballs[i];
        MmRect r;
        if (!f->active || f->kind == MM_THROWN_SPLASH || (f->kind == MM_THROWN_ACID && f->age < MM_ACID_MOUTH_TICKS)) continue;
        r = mm_fireball_rect(f);
        if (r.left >= body.right || r.right <= body.left || r.top >= body.bottom || r.bottom <= body.top) continue;
        f->active = 0;
        if (!screw && mm_health_hit(&g->health, &g->player, mm_damage_taken(&g->progress, f->kind == MM_THROWN_CHIP ? MM_CHIP_DAMAGE : f->kind == MM_THROWN_ACID ? MM_ACID_DAMAGE : MM_FIREBALL_DAMAGE), f->vx > 0))
            g->sounds |= MM_SOUND_HURT;
        return;
    }
}

/* Spikes are solid, so touching them is being right beside them. They throw her backwards. */
static void spike_contact(Game *g)
{
    const MmRect *spike = g->room->spikes;
    int x = mm_pixel(g->player.x), y = mm_pixel(g->player.y), i;
    MmRect reach = {x + g->player.hitbox.left - 1, y + g->player.hitbox.top - 1,
                    x + g->player.hitbox.right + 1, y + g->player.hitbox.bottom + 1};
    for (i = g->room->spike_count; i > 0; --i, ++spike) {
        if (reach.left >= spike->right || reach.right <= spike->left || reach.top >= spike->bottom || reach.bottom <= spike->top) continue;
        if (!mm_health_hit(&g->health, &g->player, mm_damage_taken(&g->progress, MM_SPIKE_DAMAGE), g->player.facing_left)) return;
        if (!g->health.dead) g->health.invulnerable = MM_SPIKE_INVULNERABLE_TICKS;
        g->sounds |= MM_SOUND_HURT;
        return;
    }
}

/* A blast hits everything in its box, once: enemies, and doors that any shot opens. */
static void bomb_blasts(Game *g)
{
    int i, j;
    for (i = 0; i < MM_BOMB_MAX; ++i) {
        const MmBomb *bomb = &g->bombs.bombs[i];
        MmRect blast, r;
        if (!mm_bomb_bursting(bomb)) continue;
        g->sounds |= MM_SOUND_BLAST;
        blast = mm_bomb_rect(bomb);
        hit_blocks(g, blast, MM_SHOT_BOMB);
        for (j = 0; j < g->enemies.count; ++j) {
            MmEnemy *e = &g->enemies.enemies[j];
            if (!e->active || !e->awake) continue;
            r = mm_enemy_rect(e);
            if (r.left < blast.right && r.right > blast.left && r.top < blast.bottom && r.bottom > blast.top) {
                int damage = mm_enemy_damage(e, MM_SHOT_BOMB, MM_BOMB_DAMAGE);
                if (damage) hurt_enemy(g, e, r, damage, FALSE);
            }
        }
        j = mm_lock_shot(g->door_locks, g->door_caps, g->door_lock_count, blast);
        if (hit_door(g, j, MM_SHOT_BOMB))
            g->sounds |= MM_SOUND_DOOR;
    }
}

/* A shot that overlaps an active enemy hurts it and ends in an impact; at 0 health the enemy dies.
   The impact starts one tick old so door_shots, which reads fresh impacts only, ignores it. */
static void shot_enemies(Game *g)
{
    int i, j;
    for (i = 0; i < MM_BEAM_COUNT; ++i) {
        MmBeam *b = &g->weapon.beams[i];
        int bx, by;
        MmEnemy *e;
        MmRect box;
        if (!b->active) continue;
        mm_beam_point(b, &bx, &by);
        box = (MmRect){bx - MM_BEAM_RADIUS, by - MM_BEAM_RADIUS, bx + MM_BEAM_RADIUS, by + MM_BEAM_RADIUS};
        for (j = 0; j < g->enemies.awake_count; ++j) {
            e = g->enemies.awake[j];
            if (!e->active || !e->awake || !enemy_touches(e, &box)) continue;
            hurt_enemy(g, e, mm_enemy_rect(e), mm_enemy_damage(e, b->kind, b->damage), (b->beam & MM_BEAM_ICE) != 0);
            b->active = 0;
            b->impact_ticks = MM_IMPACT_TICKS - 1;
            b->impact_x = bx; b->impact_y = by;
            break;
        }
    }
}

/* The boss: Samus against it and what it throws, her shots against both, and what it asks of the room. */
static void tick_torizo(Game *g)
{
    MmTorizo *t = &g->torizo;
    int x = mm_pixel(g->player.x), y = mm_pixel(g->player.y), events, i, hit;
    MmRect body = {x + g->player.hitbox.left, y + g->player.hitbox.top, x + g->player.hitbox.right, y + g->player.hitbox.bottom};
    if (t->state <= MM_TORIZO_STATUE || (t->state == MM_TORIZO_BEATEN && !t->prizes)) return;
    for (i = 0; i < MM_BEAM_COUNT; ++i) {
        MmBeam *b = &g->weapon.beams[i];
        MmRect box;
        int bx, by;
        if (!b->active) continue;
        mm_beam_point(b, &bx, &by);
        box = (MmRect){bx - MM_BEAM_RADIUS, by - MM_BEAM_RADIUS, bx + MM_BEAM_RADIUS, by + MM_BEAM_RADIUS};
        hit = mm_torizo_shot_at(t, &box, TRUE);
        if (hit >= 0) { /* An orb bursts, and may leave something. */
            mm_effect_add(&g->effects, MM_EFFECT_DEATH, mm_pixel(t->shots[hit].x), mm_pixel(t->shots[hit].y), MM_ENEMY_TORIZO);
            mm_torizo_shot_end(t, hit);
        } else {
            if (!mm_torizo_touches(t, &box) || !mm_torizo_hurt(t, b->kind == MM_SHOT_SUPER ? b->damage * 2 : b->damage)) continue;
            g->sounds |= MM_SOUND_ENEMY_HURT;
        }
        b->active = 0;
        b->impact_ticks = MM_IMPACT_TICKS - 1;
        b->impact_x = bx; b->impact_y = by;
    }
    events = mm_torizo_tick(t, &g->world, x + 20, g->weapon.missiles, &g->effects);
    if (!g->health.dead && !g->health.invulnerable) {
        int damage = 0, from = mm_pixel(t->x);
        hit = mm_torizo_shot_at(t, &body, FALSE);
        if (hit >= 0) {
            damage = t->shots[hit].kind == MM_TORIZO_ORB ? MM_TORIZO_DAMAGE : MM_TORIZO_WAVE_DAMAGE;
            from = mm_pixel(t->shots[hit].x) - (t->shots[hit].vx >> 8);
            if (t->shots[hit].kind == MM_TORIZO_ORB) mm_torizo_shot_end(t, hit);
        } else if (mm_torizo_touches(t, &body)) damage = MM_TORIZO_DAMAGE;
        if (damage && mm_health_hit(&g->health, &g->player, mm_damage_taken(&g->progress, damage), from < x + 20))
            g->sounds |= MM_SOUND_HURT;
    }
    if (!events) return;
    if (events & MM_TORIZO_SOUND_THUD) g->sounds |= MM_SOUND_TORIZO_STEP;
    if (events & MM_TORIZO_SOUND_CRY) g->sounds |= MM_SOUND_TORIZO_CRY;
    if (events & MM_TORIZO_SOUND_WAVE) g->sounds |= MM_SOUND_TORIZO_WAVE;
    if (events & MM_TORIZO_SOUND_BLAST) g->sounds |= MM_SOUND_BLAST;
    if (events & MM_TORIZO_SHAKES) g->shake = MM_TORIZO_SHAKE_TICKS;
    if (events & MM_TORIZO_STATUE_FALLS) {
        occlusion_holes = TRUE;
        for (i = 0; i < g->room->block_count; ++i) {
            g->broken_blocks[i] = 1;
            erase_block(g, &g->room->blocks[i].box);
        }
    }
    if (events & MM_TORIZO_WON) { g->sealed = FALSE; g->unsealed = TRUE; }
    if (events & MM_TORIZO_PRIZE) {
        int kind;
        if (g->drops.live == MM_DROP_MAX) { ++t->prizes; return; } /* It comes when one of the others goes. */
        kind = mm_drop_roll(&g->drops, MM_ENEMY_TORIZO, next_random(g), &g->health, &g->weapon);
        if (kind != MM_DROP_NOTHING) mm_drop_spawn(&g->drops, kind, t->prize_x, t->prize_y);
    }
}

/* In the ship nothing is written when it goes well: coming back to the top already tells it is done. */
static void save_game(Game *g, int station, bool quiet)
{
    static MmSave save; /* Too large for the stack. */
    bool saved;
    save.progress = g->progress;
    save.energy = g->health.energy;
    save.missiles = g->weapon.missiles;
    save.supers = g->weapon.supers;
    save.energy_max = g->health.energy_max;
    save.missiles_max = g->weapon.missiles_max;
    save.supers_max = g->weapon.supers_max;
    save.station = station;
    save.seconds = g->seconds + g->frame / 60;
    memcpy(save.explored, g->explored, sizeof save.explored);
    saved = savefile_write(&save);
    g->front = TRUE;
    if (saved && quiet) return;
    g->sounds |= MM_SOUND_SAVE;
    if (saved && station == MM_STATION_SHIP) return;
    g->item_message = saved ? SAVED_TEXT : NOT_SAVED_TEXT;
    g->item_message_ticks = ITEM_MESSAGE_TICKS;
}

/* A tick of Samus getting in or out of the ship: she has no control and nothing else moves. */
static NO_INLINE void tick_ship(Game *g)
{
    MmHealth *health = &g->health;
    MmWeapon *weapon = &g->weapon;
    bool arriving = g->ship.arriving, full = health->energy >= health->energy_max && weapon->missiles >= weapon->missiles_max &&
        weapon->supers >= weapon->supers_max;
    int events = mm_ship_tick(&g->ship, full);
    if (events & MM_SHIP_EVENT_REFILL) {
        health->energy = min(health->energy + MM_SHIP_REFILL, health->energy_max);
        weapon->missiles = min(weapon->missiles + MM_SHIP_REFILL, weapon->missiles_max);
        weapon->supers = min(weapon->supers + MM_SHIP_REFILL, weapon->supers_max);
    }
    if (events & MM_SHIP_EVENT_OPENS) XGM2_playPCMEx(hatch_open_sfx, sizeof(hatch_open_sfx), SOUND_PCM_CH3, 13, TRUE, FALSE);
    if (events & MM_SHIP_EVENT_SHUTS) XGM2_playPCMEx(hatch_shut_sfx, sizeof(hatch_shut_sfx), SOUND_PCM_CH3, 13, TRUE, FALSE);
    if (events & MM_SHIP_EVENT_SAVE) save_game(g, MM_STATION_SHIP, arriving); /* A new game is saved without a word, as in the original. */
    if (g->ship.state == MM_SHIP_IDLE) ship_in_front(FALSE);
}

/* Samus touching an item takes it: its sprite goes, its name shows and its effect is immediate. */
static void collect_items(Game *g, MmRect body)
{
    u16 i;
    for (i = 0; i < g->room->item_count && i < MM_ROOM_MAX_ITEMS; ++i) {
        const MmItem *item = &g->room->items[i];
        if (!mm_item_touched(item, body) ||
            !mm_item_collect(&g->progress, item, &g->health, &g->weapon)) continue;
        if (g->item_sprites[i]) SPR_releaseSprite(g->item_sprites[i]);
        g->item_sprites[i] = NULL;
        mm_progress_apply(&g->progress, &g->player, &g->weapon);
        g->item_message = game_item_names[item->kind];
        g->item_message_ticks = ITEM_NAME_TICKS;
        g->item_pause = MM_ITEM_PAUSE_TICKS;
        if (torizo_room(g)) mm_torizo_wake(&g->torizo);
        g->sounds |= MM_SOUND_ITEM;
    }
}

/* In and out of the water, and the air she lets out under it. The numbers are the original's. */
#define BUBBLES_PERIOD 128
#define BUBBLES_DEPTH 24
static void touch_water(Game *g, bool was_wet)
{
    const MmBody *p = &g->player;
    int x = mm_pixel(p->x) + (p->hitbox.left + p->hitbox.right) / 2, y = mm_pixel(p->y);
    if (p->wet != was_wet) {
        g->sounds |= p->wet ? MM_SOUND_WATER_IN : MM_SOUND_WATER_OUT;
        /* A ball that rolls in, or a Samus standing, only gets her feet wet. */
        if (p->grounded && (p->ball || !p->vx)) add_steps(g, x, y + p->hitbox.bottom - 4, 4, -3, 0);
        else mm_effect_add(&g->effects, MM_EFFECT_SPLASH, x, g->room->water, 0);
    }
    if (p->wet && !(g->frame & (BUBBLES_PERIOD - 1)) && y + p->hitbox.top - BUBBLES_DEPTH >= g->room->water) {
        mm_effect_add(&g->effects, MM_EFFECT_BUBBLES, x, y + p->hitbox.top + 6, 0);
        g->sounds |= MM_SOUND_BUBBLES;
    }
}

static void play_spin(const Game *g)
{
    if (g->player.submerged) { /* Not a loop: once a turn. */
        XGM2_playPCMEx(spin_water_sfx, sizeof(spin_water_sfx), SOUND_PCM_CH2, 14, FALSE, FALSE);
        return;
    }
    if (mm_has(&g->progress, MM_ITEM_SCREW_ATTACK))
        XGM2_playPCMEx(screw_sfx, sizeof(screw_sfx), SOUND_PCM_CH2, 14, FALSE, TRUE);
    else XGM2_playPCMEx(spin_sfx, sizeof(spin_sfx), SOUND_PCM_CH2, 14, FALSE, TRUE);
}

/* The low energy alarm loops on Samus's channel while nothing else is there: any other sound of hers takes the
   channel, and the alarm comes back once it has played. */
static void sound_alarm(Game *g, MmPose pose_before)
{
    MmPose pose = g->player.pose;
    if (g->sounds & (MM_SOUND_ENERGY | MM_SOUND_AMMO | MM_SOUND_HURT | MM_SOUND_SAVE) || g->player.spin_jumping ||
        (pose != pose_before && (pose == MM_POSE_LAND || pose == MM_POSE_SPIN_LAND || pose_before == MM_POSE_SPIN))) g->alarm = FALSE;
    else if (g->health.energy > MM_ALARM_ENERGY || g->health.dead) {
        if (g->alarm) XGM2_stopPCM(SOUND_PCM_CH2);
        g->alarm = FALSE;
    } else if (!g->alarm && !(g->frame & 15) && !XGM2_isPlayingPCM(SOUND_PCM_CH2_MSK)) {
        XGM2_playPCMEx(low_energy_sfx, sizeof(low_energy_sfx), SOUND_PCM_CH2, 14, FALSE, TRUE);
        g->alarm = TRUE;
    }
}

/* PCM sound effects from res/sound/Sound-Effects. XGM2 has three PCM channels: channel 1 stays
   free for the music; channel 3 carries what a shot does (firing, weapon click, enemy hits, doors) and
   channel 2 what happens to Samus (spin loop, landing, damage, pickups). Within a tick the last sound
   of a channel wins, so the calls go from the least to the most important. */
static void play_sounds(Game *g, MmPose pose_before, bool was_submerged)
{
    MmPose pose = g->player.pose;
    /* The ray hums until the eye loses her. Any other sound takes its channel; it is polled only now and then. */
    if (g->sounds & MM_SOUND_EYE_OFF) XGM2_stopPCM(SOUND_PCM_CH3);
    else if (g->room_index == EYE_ROOM && g->eye.state == MM_EYE_ACTIVE && !(g->frame & 15) && !XGM2_isPlayingPCM(SOUND_PCM_CH3_MSK))
        XGM2_playPCMEx(eye_ray_sfx, sizeof(eye_ray_sfx), SOUND_PCM_CH3, 5, FALSE, TRUE);
    if (g->sounds & MM_SOUND_BUBBLES) {
        if (next_random(g) & 1) XGM2_playPCMEx(bubble_1_sfx, sizeof(bubble_1_sfx), SOUND_PCM_CH3, 14, FALSE, FALSE);
        else XGM2_playPCMEx(bubble_2_sfx, sizeof(bubble_2_sfx), SOUND_PCM_CH3, 14, FALSE, FALSE);
    }
    if (g->sounds & MM_SOUND_WATER_IN)
        XGM2_playPCMEx(water_enter_sfx, sizeof(water_enter_sfx), SOUND_PCM_CH3, 15, FALSE, FALSE);
    if (g->sounds & MM_SOUND_WATER_OUT)
        XGM2_playPCMEx(water_leave_sfx, sizeof(water_leave_sfx), SOUND_PCM_CH3, 15, FALSE, FALSE);
    if (g->weapon.fired) {
        if (g->weapon.fired_kind == MM_WEAPON_MISSILE)
            XGM2_playPCMEx(missile_sfx, sizeof(missile_sfx), SOUND_PCM_CH3, 15, FALSE, FALSE);
        else if (g->weapon.fired_kind == MM_WEAPON_SUPER)
            XGM2_playPCMEx(super_sfx, sizeof(super_sfx), SOUND_PCM_CH3, 15, FALSE, FALSE);
        else if (g->weapon.fired_beam == (MM_BEAM_CHARGED | MM_BEAM_ICE) || g->weapon.fired_beam > (MM_BEAM_CHARGED | MM_BEAM_WAVE))
            XGM2_playPCMEx(ice_charged_sfx, sizeof(ice_charged_sfx), SOUND_PCM_CH3, 15, FALSE, FALSE);
        else if (g->weapon.fired_beam & MM_BEAM_CHARGED)
            XGM2_playPCMEx(charged_sfx, sizeof(charged_sfx), SOUND_PCM_CH3, 15, FALSE, FALSE);
        else if (g->weapon.fired_beam & MM_BEAM_ICE)
            XGM2_playPCMEx(ice_sfx, sizeof(ice_sfx), SOUND_PCM_CH3, 15, FALSE, FALSE);
        else if (g->weapon.fired_beam & MM_BEAM_WAVE)
            XGM2_playPCMEx(wave_sfx, sizeof(wave_sfx), SOUND_PCM_CH3, 15, FALSE, FALSE);
        else
            XGM2_playPCMEx(beam_sfx, sizeof(beam_sfx), SOUND_PCM_CH3, 15, FALSE, FALSE);
    }
    if (g->sounds & MM_SOUND_CHARGE)
        XGM2_playPCMEx(charge_sfx, sizeof(charge_sfx), SOUND_PCM_CH3, 15, FALSE, FALSE);
    /* Only the spin and the wall kick make the spin sound, looped while spinning; a standing jump is silent. */
    if (g->player.spin_jumping && (g->player.jumped || g->player.space_jumped || g->player.submerged != was_submerged ||
                                   (g->player.submerged && g->spin_turned))) play_spin(g);
    g->spin_turned = FALSE;
    if (pose != pose_before && (pose == MM_POSE_LAND || pose == MM_POSE_SPIN_LAND))
        XGM2_playPCMEx(land_sfx, sizeof(land_sfx), SOUND_PCM_CH2, 15, FALSE, FALSE);
    else if (!g->player.spin_jumping && pose_before == MM_POSE_SPIN && pose != MM_POSE_SPIN)
        XGM2_stopPCM(SOUND_PCM_CH2);
    if (g->sounds >= MM_SOUND_ENEMIES) {
        if (g->sounds & MM_SOUND_ENEMIES * MM_ENEMY_BIT)
            XGM2_playPCMEx(maw_bite_sfx, sizeof(maw_bite_sfx), SOUND_PCM_CH3, 15, FALSE, FALSE);
        if (g->sounds & MM_SOUND_ENEMIES * MM_ENEMY_DIVED)
            XGM2_playPCMEx(skree_dive_sfx, sizeof(skree_dive_sfx), SOUND_PCM_CH3, 15, FALSE, FALSE);
        if (g->sounds & MM_SOUND_ENEMIES * MM_ENEMY_BURROWED)
            XGM2_playPCMEx(skree_burrow_sfx, sizeof(skree_burrow_sfx), SOUND_PCM_CH3, 15, FALSE, FALSE);
        if (g->sounds & MM_SOUND_ENEMIES * MM_ENEMY_ROSE)
            XGM2_playPCMEx(alcoon_rise_sfx, sizeof(alcoon_rise_sfx), SOUND_PCM_CH3, 15, FALSE, FALSE);
        if (g->sounds & MM_SOUND_ENEMIES * MM_ENEMY_SPAT)
            XGM2_playPCMEx(alcoon_spit_sfx, sizeof(alcoon_spit_sfx), SOUND_PCM_CH3, 15, FALSE, FALSE);
        if (g->sounds & MM_SOUND_ENEMIES * MM_ENEMY_SWOOPED)
            XGM2_playPCMEx(rio_swoop_sfx, sizeof(rio_swoop_sfx), SOUND_PCM_CH3, 15, FALSE, FALSE);
        if (g->sounds & MM_SOUND_ENEMIES * MM_ENEMY_ACID)
            XGM2_playPCMEx(kihunter_spit_sfx, sizeof(kihunter_spit_sfx), SOUND_PCM_CH3, 15, FALSE, FALSE);
        if (g->sounds & MM_SOUND_TORIZO_STEP)
            XGM2_playPCMEx(torizo_step_sfx, sizeof(torizo_step_sfx), SOUND_PCM_CH3, 15, FALSE, FALSE);
        if (g->sounds & MM_SOUND_TORIZO_WAVE)
            XGM2_playPCMEx(torizo_wave_sfx, sizeof(torizo_wave_sfx), SOUND_PCM_CH3, 15, FALSE, FALSE);
        if (g->sounds & MM_SOUND_TORIZO_CRY)
            XGM2_playPCMEx(torizo_cry_sfx, sizeof(torizo_cry_sfx), SOUND_PCM_CH3, 15, FALSE, FALSE);
    }
    if (g->sounds & MM_SOUND_BLOCK)
        XGM2_playPCMEx(block_sfx, sizeof(block_sfx), SOUND_PCM_CH3, 15, FALSE, FALSE);
    if (g->sounds & MM_SOUND_BOMB_LAID)
        XGM2_playPCMEx(bomb_lay_sfx, sizeof(bomb_lay_sfx), SOUND_PCM_CH3, 15, FALSE, FALSE);
    if (g->sounds & MM_SOUND_BLAST)
        XGM2_playPCMEx(bomb_sfx, sizeof(bomb_sfx), SOUND_PCM_CH3, 15, FALSE, FALSE);
    if (g->sounds & MM_SOUND_DOOR)
        XGM2_playPCMEx(door_sfx, sizeof(door_sfx), SOUND_PCM_CH3, 15, FALSE, FALSE);
    if (g->sounds & MM_SOUND_ENEMY_HURT)
        XGM2_playPCMEx(enemy_hurt_sfx, sizeof(enemy_hurt_sfx), SOUND_PCM_CH3, 15, FALSE, FALSE);
    if (g->sounds & MM_SOUND_ENEMY_DEATH)
        XGM2_playPCMEx(enemy_death_sfx, sizeof(enemy_death_sfx), SOUND_PCM_CH3, 15, FALSE, FALSE);
    if (g->sounds & MM_SOUND_ENERGY)
        XGM2_playPCMEx(energy_sfx, sizeof(energy_sfx), SOUND_PCM_CH2, 15, FALSE, FALSE);
    if (g->sounds & MM_SOUND_AMMO)
        XGM2_playPCMEx(ammo_sfx, sizeof(ammo_sfx), SOUND_PCM_CH2, 15, FALSE, FALSE);
    if (g->sounds & MM_SOUND_SAVE)
        XGM2_playPCMEx(save_sfx, sizeof(save_sfx), SOUND_PCM_CH2, 15, FALSE, FALSE);
    if (g->sounds & MM_SOUND_HURT)
        XGM2_playPCMEx(hurt_sfx, sizeof(hurt_sfx), SOUND_PCM_CH2, 15, FALSE, FALSE);
    /* A pickup in the middle of a spin silences its loop; it returns once the pickup has played. The
       driver takes a moment to report a new sample, so the channel is polled only now and then. */
    if (g->sounds & (MM_SOUND_ENERGY | MM_SOUND_AMMO | MM_SOUND_ITEM | MM_SOUND_HURT | MM_SOUND_SAVE)) g->spin_silenced = TRUE;
    else if (!g->player.spin_jumping || g->player.jumped) g->spin_silenced = FALSE;
    else if (g->spin_silenced && !(g->frame & 15) && !XGM2_isPlayingPCM(SOUND_PCM_CH2_MSK)) {
        if (!g->player.submerged) play_spin(g);
        g->spin_silenced = FALSE;
    }
    sound_alarm(g, pose_before);
    if (g->sounds & MM_SOUND_ITEM) { /* Alone: everything else stops. */
        game_pause(g);
        XGM2_playPCMEx(item_fanfare, sizeof(item_fanfare), SOUND_PCM_CH1, 15, TRUE, FALSE);
    }
}

/* Changes the music with the room, and goes from its opening to its body. The driver takes a moment to report a
   new sample as playing, so the opening is not polled in its first half second. */
void game_music(Game *g)
{
    if (g->item_pause) return;
    if (g->music != room_music(g)) { start_music(g); return; }
    if (g->music_looping || g->frame - g->music_start < 30) return;
    /* The driver is slow to answer: not in the tick that already gave it a sound. */
    if (g->sounds || g->weapon.fired || XGM2_isPlayingPCM(SOUND_PCM_CH1_MSK)) return;
    music_body(g->music);
    g->music_looping = TRUE;
}

static void load_next_room(Game *g, u16 room, Vect2D_s16 spawn, int from_door)
{
    if (game_change_room(g, room, spawn, from_door)) return;
    VDP_drawText("Unable to load room", 1, 1);
    while (1) SYS_doVBlankProcess();
}

void game_update(Game *g, MmInput input)
{
    u16 steps = 1, row, i;
    /* A 60 Hz simulation also runs at the same speed on a 50 Hz console. */
    if (SYS_isPAL() && ++g->pal_phase == 5) { steps = 2; g->pal_phase = 0; }
    if (g->item_pause) { /* The picture stays as it is, with the item's name on it. */
        g->item_pause = g->item_pause > steps ? g->item_pause - steps : 0;
        if (!g->item_pause) start_music(g);
        return;
    }
    while (steps--) {
        MmPose pose_before = g->player.pose;
        bool was_wet = g->player.wet, was_submerged = g->player.submerged;
        int selected_before = g->weapon.selected, station;
        ++g->frame;
        g->sounds = 0;
        if (g->item_message_ticks && !--g->item_message_ticks) g->item_message = NULL;
        if (ride_starts(g, &input)) {
            g->ride = MM_RIDE_LEAVING;
            mm_weapon_clear_shots(&g->weapon);
            mm_bombs_init(&g->bombs);
        }
        if (g->ride) {
            mm_health_tick(&g->health);
            sync_solids(g); /* The door she came through still shuts. */
            tick_effects(g);
            tick_ride(g);
            input.down_pressed = input.up_pressed = 0;
            continue;
        }
        if (g->ship.state != MM_SHIP_IDLE) {
            tick_effects(g);
            tick_ship(g);
            play_sounds(g, pose_before, was_submerged);
            continue;
        }
        if (input.axis || input.aim_diagonal || input.jump_pressed || input.shoot_pressed || input.up_pressed ||
            input.down_pressed || g->health.stun) g->front = FALSE;
        station = input.down_pressed && !g->player.crouching ? station_near(g) : -1;
        if (station > MM_STATION_SHIP) input.down_pressed = input.aim_y = 0; /* She stands in the capsule. */
        if (g->front) input.aim_y = 0; /* Still held from the way down, or from saving: it is not a crouch. */
        if (g->shake) --g->shake;
        mm_health_tick(&g->health);
        sync_solids(g);
        if (g->held) { /* In a maw's pincers she can only shoot. */
            input.axis = input.aim_y = input.aim_diagonal = 0;
            input.jump_pressed = input.jump_held = input.down_pressed = input.up_pressed = 0;
        }
        if (g->health.stun > 0) input.axis = 0; /* Thrown by a hit: no steering. */
        {
            /* Letting go of a full charge is a shot: it ends a spin and shows the shooting pose. */
            MmInput body = input;
            if (g->weapon.charge >= MM_CHARGE_TICKS && !input.shoot_held && !g->player.ball) body.shoot_pressed = 1;
            mm_tick(&g->world, &g->player, body);
        }
        if (g->room->water) touch_water(g, was_wet);
        if (g->room_index == ROOM_CRATERIA_9 && !(g->progress.abilities & MM_CRATERIA_MAP) &&
            g->player.grounded && !g->player.ball && !g->player.crouching &&
            mm_pixel(g->player.y) + g->player.hitbox.bottom == 192) {
            int center = mm_pixel(g->player.x) + 20;
            if ((input.axis > 0 && center >= 134 && center < 144) ||
                (input.axis < 0 && center >= 208 && center <= 218)) {
                g->progress.abilities |= MM_CRATERIA_MAP;
                g->map_column = -1;
                g->item_message = "MAPA DE CRATERIA";
                g->item_message_ticks = ITEM_NAME_TICKS;
                g->sounds |= MM_SOUND_AMMO;
            }
        }
        /* Ice blocks are Samus's alone: shots must reach the enemy inside. */
        g->world.solid_count = g->door_solid_count;
        {
            MmRect view = {g->camera.x, g->camera.y, g->camera.x + VIEW_WIDTH, g->camera.y + VIEW_HEIGHT};
            mm_enemy_tick(&g->world, &g->player, &g->enemies, &view);
        }
        g->sounds |= g->enemies.events * MM_SOUND_ENEMIES;
        g->held = mm_maw_hold(&g->world, &g->player, &g->enemies);
        enemy_contact(g);
        if (g->room->spike_count) spike_contact(g);
        if (input.weapon_pressed) mm_weapon_cycle(&g->weapon);
        /* The shot leaves from the cannon of the pose that will be on screen. */
        row = samus_row(g);
        mm_weapon_tick(&g->weapon, &g->world, &g->player, input, g->camera,
                       player_muzzle[row][0], player_muzzle[row][1]);
        if (g->weapon.charge == CHARGE_SHOWN_TICKS) g->sounds |= MM_SOUND_CHARGE;
        if (g->weapon.selected != selected_before)
            XGM2_playPCMEx(select_sfx, sizeof(select_sfx), SOUND_PCM_CH3, 15, FALSE, FALSE);
        mm_bombs_tick(&g->bombs, &g->player, input.shoot_pressed && mm_has(&g->progress, MM_ITEM_BOMBS));
        if (g->bombs.laid) g->sounds |= MM_SOUND_BOMB_LAID;
        bomb_blasts(g);
        /* A beam that stopped on a door cap is that door's shot. */
        shot_enemies(g);
        if (torizo_room(g)) tick_torizo(g);
        tick_watchers(g);
        tick_effects(g);
        {
            int live = g->drops.live;
            int px = mm_pixel(g->player.x), py = mm_pixel(g->player.y);
            MmRect body = {px + g->player.hitbox.left, py + g->player.hitbox.top,
                           px + g->player.hitbox.right, py + g->player.hitbox.bottom};
            {
                int taken;
                mm_drop_tick(&g->drops);
                taken = mm_drop_collect(&g->drops, body, &g->health, &g->weapon);
                if (taken & (1 << MM_DROP_ENERGY | 1 << MM_DROP_BIG_ENERGY)) g->sounds |= MM_SOUND_ENERGY;
                if (taken & (1 << MM_DROP_MISSILE | 1 << MM_DROP_SUPER)) g->sounds |= MM_SOUND_AMMO;
            }
            if (g->drops.live != live) for (i = 0; i < MM_DROP_MAX; ++i) {
                MmDrop *d = &g->drops.drops[i];
                if (!d->active && d->respawn >= 0) {
                    mm_zebbo_respawn(&g->enemies.enemies[d->respawn]);
                    d->respawn = -1;
                }
            }
            collect_items(g, body);
        }
        if (station == MM_STATION_SHIP && !g->health.dead) {
            stand_on_ship(g);
            mm_weapon_clear_shots(&g->weapon);
            mm_bombs_init(&g->bombs);
            mm_ship_board(&g->ship);
            ship_in_front(TRUE);
        } else if (station >= 0 && !g->health.dead) save_game(g, station, FALSE);
        door_shots(g);
        play_sounds(g, pose_before, was_submerged);
        /* Presses count once, even when a PAL frame runs two ticks. */
        input.jump_pressed = 0;
        input.shoot_pressed = 0;
        input.down_pressed = 0;
        input.up_pressed = 0;
        input.weapon_pressed = 0;
    }
    game_music(g);
    if (g->health.dead) { g->over = TRUE; return; }
    if (ride_leaves(g)) {
        const RoomElevator *way = room_get(g->room->elevator->target_room)->elevator;
        load_next_room(g, g->room->elevator->target_room, (Vect2D_s16){way->x - 20, way->away - SAMUS_FEET}, MM_FROM_ELEVATOR);
        return;
    }
    if (!g->ride) {
        int door = door_touched(g);
        if (door >= 0) {
            const RoomDoorDef *def = &g->room->doors[door];
            load_next_room(g, def->target_room, def->target_spawn, door);
            return;
        }
    }
    render(g);
}

void game_frame(Game *g)
{
    u16 buttons = JOY_readJoypad(JOY_1);
    u16 pressed = buttons & ~g->input.previous;
    MmInput input;
    if ((pressed & BUTTON_START) && !g->item_pause) { pause_screen(g); return; }
    input = mm_input(&g->input, buttons, BUTTON_LEFT, BUTTON_RIGHT, BUTTON_C);
    input.run_held = (buttons & BUTTON_B) != 0;
    input.shoot_held = (buttons & BUTTON_A) != 0;
    input.shoot_pressed = (pressed & BUTTON_A) != 0;
    input.aim_y = ((buttons & BUTTON_DOWN) != 0) - ((buttons & BUTTON_UP) != 0);
    input.aim_diagonal = ((buttons & BUTTON_Z) != 0) - ((buttons & BUTTON_Y) != 0);
    input.jump_held = (buttons & BUTTON_C) != 0;
    input.down_pressed = (pressed & BUTTON_DOWN) != 0;
    input.up_pressed = (pressed & BUTTON_UP) != 0;
    /* MODE (Super Metroid's SELECT) cycles the weapon, as in the original;
       START opens the map and the equipment. X is an alternative. */
    input.weapon_pressed = (pressed & (BUTTON_MODE | BUTTON_X)) != 0;
    game_update(g, input);
}
