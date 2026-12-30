#include "pause.h"
#include "water.h"
#include "resources.h"
#include "pause_art.h"
#include "world_map.h"

#define FADE_FRAMES 10
#define NAME_ROW 5
#define BUTTON_ROW 25
#define DETAIL_ROW 27
/* The map cells inside the frame. */
#define VIEW_COLUMN 1
#define VIEW_ROW 6
#define VIEW_COLUMNS 30
#define VIEW_ROWS 18
#define SCROLL_FRAMES 4 /* A cell for each of these while the d-pad is held. */
#define BLINK_BIT 8
/* The arrows go from black to yellow and back in steps, the first one longer. */
#define ARROW_REST 15
#define ARROW_STEP 3
#define ARROW_CYCLE (ARROW_REST + 13 * ARROW_STEP)
#define LIT_FRAMES 5
#define LIT_KEY 0x2EE
#define LIT_START 0x24E
/* The brackets around Samus's cell open and close: how far out, for how many frames, as measured in the original. */
#define PULSE_FRAMES 24
/* Middle of the ship, in the Landing Site. */
#define SHIP_X 1173
#define SHIP_Y 1092

/* PAL2 and PAL3 write an item that is on and one that is off, in the original's colors: 1 is the box, 3 the letters. */
#define ON PAL2
#define OFF PAL3
#define ON_BOX 0x0AE
#define ON_TEXT 0x804
#define OFF_BOX 0x888
#define OFF_TEXT 0x222

/* Entries of PAL1 that light the cell Samus is in (game.c); the screens keep the room's. */
static const u8 lit[2] = {12, 15};

static const u16 arrow_colors[8] = {0x000, 0x022, 0x044, 0x066, 0x088, 0x0AA, 0x0AC, 0x0EE};

typedef struct { u8 kind, column, row, width; } Entry; /* The names are in pause_names, in the same order. */
#define ENTRY_COUNT 9
#define LEFT_ENTRIES 3 /* The beams; the rest is on the right. */
static const Entry entries[ENTRY_COUNT] = {
    {MM_ITEM_CHARGE, 4, 16, 4}, {MM_ITEM_ICE, 4, 17, 4}, {MM_ITEM_WAVE, 4, 18, 4},
    {MM_ITEM_VARIA, 21, 9, 8},
    {MM_ITEM_MORPH_BALL, 21, 13, 8}, {MM_ITEM_BOMBS, 21, 14, 8}, {MM_ITEM_SCREW_ATTACK, 21, 16, 8},
    {MM_ITEM_HIGH_JUMP, 21, 19, 8}, {MM_ITEM_SPACE_JUMP, 21, 20, 8}
};

/* All the drawing below writes to the VDP by hand: call it with the interrupts off. */
static void put_tile(u16 tile, u16 x, u16 y)
{
    VDP_setTileMapXY(WINDOW, TILE_ATTR_FULL(PAL1, TRUE, FALSE, FALSE, TILE_USER_INDEX) + tile, x, y);
}

static void put_text(const char *text, u16 palette, u16 x, u16 y)
{
    VDP_setTextPalette(palette);
    VDP_drawText(text, x, y);
}

static void put_screen(const u16 *cells)
{
    VDP_setTileMapDataRectEx(WINDOW, cells, TILE_ATTR_FULL(PAL1, TRUE, FALSE, FALSE, TILE_USER_INDEX),
                             0, PAUSE_ROW, 32, PAUSE_ROWS, 32, CPU);
}

static u16 map_tile(const Game *g, u16 column, u16 row)
{
    u8 walls = world_map_walls[g->area][row][column];
    int visited = mm_map_explored(g->explored[g->area], column, row);
    if (walls == MM_MAP_NONE || (!visited && !game_map_revealed(g)))
        return TILE_ATTR_FULL(PAL1, TRUE, FALSE, FALSE, TILE_USER_INDEX + PAUSE_EMPTY);
    return TILE_ATTR_FULL(PAL0, TRUE, FALSE, FALSE, g->hud_tile + (visited ? MM_HUD_MAP_ROOM : MM_HUD_MAP_REVEALED) + walls);
}

static void put_sprite(u16 i, u16 size, bool vflip, bool hflip, u16 tile, bool shown, s16 x, s16 y)
{
    VDP_setSpriteFull(i, shown ? x : -32, shown ? y : -32, size, TILE_ATTR_FULL(PAL2, TRUE, vflip, hflip, TILE_USER_INDEX + tile),
                      i + 1 < PAUSE_SPRITES ? i + 1 : 0);
}

/* On a cell of the map and moved from it; out of the screen when the map does not show the cell. */
static void put_mark(const Pause *p, u16 i, bool vflip, bool hflip, u16 tile, s16 column, s16 row, s16 dx, s16 dy)
{
    s16 x = column - p->left, y = row - p->top;
    put_sprite(i, SPRITE_SIZE(1, 1), vflip, hflip, tile, p->screen == PAUSE_MAP && x >= 0 && y >= 0 && x < VIEW_COLUMNS && y < VIEW_ROWS,
               (VIEW_COLUMN + x) * 8 + dx, (VIEW_ROW + y) * 8 + dy);
}

/* On each side of the map where there is more to see. */
static void draw_arrows(const Pause *p)
{
    bool map = p->screen == PAUSE_MAP, left = map && p->left > p->first_column, right = map && p->left + VIEW_COLUMNS <= p->last_column;
    bool up = map && p->top > p->first_row, down = map && p->top + VIEW_ROWS <= p->last_row;
    u16 beat = p->ticks, step = beat < ARROW_REST ? 0 : 1 + divu(beat - ARROW_REST, ARROW_STEP);
    u16 i;
    for (i = 0; i < 2; ++i) {
        put_sprite(6 + i, SPRITE_SIZE(1, 1), i, TRUE, PAUSE_ARROW_RIGHT, left, 12, 113 + 7 * i);
        put_sprite(8 + i, SPRITE_SIZE(1, 1), i, FALSE, PAUSE_ARROW_RIGHT, right, 236, 113 + 7 * i);
        put_sprite(10 + i, SPRITE_SIZE(1, 1), TRUE, i, PAUSE_ARROW_DOWN, up, 120 + 7 * i, 52);
        put_sprite(12 + i, SPRITE_SIZE(1, 1), FALSE, i, PAUSE_ARROW_DOWN, down, 120 + 7 * i, 180);
    }
    PAL_setColors(PAL2 * 16 + PAUSE_ARROW_COLOR, &arrow_colors[step < 8 ? step : 14 - step], 1, DMA_QUEUE);
}

static void draw_lit_button(const Pause *p)
{
    bool left = p->lit == PAUSE_KEY_LEFT;
    if (p->lit == PAUSE_KEY_START) put_sprite(14, SPRITE_SIZE(4, 2), FALSE, FALSE, PAUSE_LIT_START, TRUE, 128, 200);
    else put_sprite(14, SPRITE_SIZE(3, 1), FALSE, FALSE, left || p->screen == PAUSE_MAP ? PAUSE_KEY_B : PAUSE_KEY_A,
                    p->lit != PAUSE_KEY_NONE, left ? 12 : 220, 204);
}

/* The brackets around the cell Samus is in and, below them, her ship. The list starts at them: the sprites of the
   room are not drawn. */
static void draw_sprites(const Pause *p, const Game *g)
{
    s16 beat = p->frame % PULSE_FRAMES, out = beat < 8 ? 2 : beat < 12 || beat >= 20 ? 1 : 0;
    int column, row;
    u16 i;
    for (i = 0; i < 4; ++i)
        put_mark(p, i, i >> 1, i & 1, PAUSE_CORNER, g->map_node ? g->map_column : -1, g->map_row,
                 i & 1 ? 4 + out : -4 - out, i >> 1 ? 4 + out : -4 - out);
    mm_map_cell(&world_nodes[WORLD_NODE_91F8], SHIP_X, SHIP_Y, &column, &row);
    if (g->area != world_nodes[WORLD_NODE_91F8].area) column = -1;
    for (i = 0; i < 2; ++i)
        put_mark(p, 4 + i, FALSE, i, PAUSE_SHIP, column, row, i ? 4 : -4, -2);
    draw_arrows(p);
    draw_lit_button(p);
    VDP_updateSprites(PAUSE_SPRITES, DMA_QUEUE);
}

static void draw_map_cells(const Pause *p, const Game *g)
{
    static u16 line[VIEW_COLUMNS];
    u16 x, y;
    for (y = 0; y < VIEW_ROWS; ++y) {
        for (x = 0; x < VIEW_COLUMNS; ++x) line[x] = map_tile(g, p->left + x, p->top + y);
        VDP_setTileMapDataRect(WINDOW, line, VIEW_COLUMN, VIEW_ROW + y, VIEW_COLUMNS, 1, VIEW_COLUMNS, CPU);
    }
}

static bool any_entry(const Game *g)
{
    u16 i;
    for (i = 0; i < ENTRY_COUNT; ++i) if (mm_owned(&g->progress, entries[i].kind)) return TRUE;
    return FALSE;
}

static void draw_entry(const Pause *p, const Game *g, u16 i)
{
    const Entry *e = &entries[i];
    u16 k, on = mm_has(&g->progress, e->kind), palette;
    if (!mm_owned(&g->progress, e->kind)) return;
    put_tile(on ? PAUSE_DOT_ON : PAUSE_DOT_OFF, e->column, e->row);
    /* The selected one blinks to white on black. */
    palette = i == p->item && !(p->frame & BLINK_BIT) ? PAL0 : on ? ON : OFF;
    for (k = 0; k < e->width; ++k)
        VDP_setTileMapXY(WINDOW, TILE_ATTR_FULL(palette, TRUE, FALSE, FALSE, TILE_USER_INDEX) + pause_names[i][k], e->column + 1 + k, e->row);
}

/* What depends on what is on: Samus's outline, the name of the selected item and what the button does to it. */
static void draw_equipment(const Pause *p, const Game *g)
{
    const Entry *e = &entries[p->item];
    bool on = mm_has(&g->progress, e->kind);
    char text[34];
    u16 i;
    VDP_setTileMapDataRectEx(WINDOW, pause_outlines[mm_has(&g->progress, MM_ITEM_HIGH_JUMP) + 2 * mm_has(&g->progress, MM_ITEM_VARIA)],
                             TILE_ATTR_FULL(PAL1, TRUE, FALSE, FALSE, TILE_USER_INDEX),
                             OUTLINE_COLUMN, OUTLINE_ROW, OUTLINE_COLUMNS, OUTLINE_ROWS, OUTLINE_COLUMNS, CPU);
    for (i = 0; i < ENTRY_COUNT; ++i) draw_entry(p, g, i);
    for (i = 0; i < 32; ++i) put_tile(0, i, DETAIL_ROW);
    if (any_entry(g)) {
        sprintf(text, "%s: %s", game_item_names[e->kind], on ? "EM USO" : "FORA DE USO");
        put_text(text, PAL0, (32 - strlen(text)) / 2, DETAIL_ROW);
    }
    VDP_setTileMapDataRectEx(WINDOW, pause_actions[!any_entry(g) ? 0 : on ? 1 : 2], TILE_ATTR_FULL(PAL1, TRUE, FALSE, FALSE, TILE_USER_INDEX),
                             PAUSE_ACTION_COLUMN, BUTTON_ROW, PAUSE_ACTION_COLUMNS, 2, PAUSE_ACTION_COLUMNS, CPU);
}

static void draw_screen(Pause *p, const Game *g)
{
    SYS_disableInts();
    if (p->screen == PAUSE_MAP) {
        put_screen(pause_map_screen);
        put_text(g->area == MM_MAP_BRINSTAR ? "BRINSTAR" : "CRATERIA", PAL0, 12, NAME_ROW);
        draw_map_cells(p, g);
    } else {
        put_screen(pause_equipment_screen);
        draw_equipment(p, g);
    }
    draw_sprites(p, g);
    SYS_enableInts();
}

/* Where the view starts, on an axis: on Samus, held inside the map. */
static s16 centred(s16 at, s16 view, s16 size)
{
    at -= view / 2;
    return at < 0 ? 0 : at > size - view ? size - view : at;
}

static void fade_screen_in(const Pause *p)
{
    u16 colors[64], i;
    memcpy(colors, p->colors, 16 * sizeof(u16));
    memcpy(&colors[16], pause_colors.data, 16 * sizeof(u16));
    for (i = 0; i < 2; ++i) colors[16 + lit[i]] = p->colors[16 + lit[i]];
    memcpy(&colors[32], pause_sprite_colors, 16 * sizeof(u16));
    memcpy(&colors[48], pause_button_colors, 16 * sizeof(u16));
    colors[32 + 1] = ON_BOX; colors[32 + 3] = ON_TEXT;
    colors[48 + 1] = OFF_BOX; colors[48 + 3] = OFF_TEXT;
    fade_in(colors, FADE_FRAMES);
}

void pause_open(Pause *p, Game *g)
{
    s16 column, row;
    u16 i;
    game_pause(g);
    XGM2_playPCMEx(map_sfx, sizeof(map_sfx), SOUND_PCM_CH2, 15, FALSE, FALSE);
    SYS_doVBlankProcess(); /* Colors still in the queue reach the VDP before they are read. */
    PAL_getColors(0, p->colors, 64);
    water_dry(p->colors);
    fade_out(FADE_FRAMES);
    water_hold(TRUE);
    p->screen = PAUSE_MAP;
    p->frame = p->ticks = 0;
    p->lit = PAUSE_KEY_NONE;
    p->turning = FALSE;
    p->first_column = MM_MAP_COLUMNS; p->first_row = MM_MAP_ROWS;
    p->last_column = p->last_row = -1;
    for (row = 0; row < MM_MAP_ROWS; ++row) for (column = 0; column < MM_MAP_COLUMNS; ++column) {
        if (world_map_walls[g->area][row][column] == MM_MAP_NONE ||
            (!game_map_revealed(g) && !mm_map_explored(g->explored[g->area], column, row))) continue;
        if (column < p->first_column) p->first_column = column;
        if (column > p->last_column) p->last_column = column;
        if (row < p->first_row) p->first_row = row;
        if (row > p->last_row) p->last_row = row;
    }
    p->left = centred(g->map_column, VIEW_COLUMNS, MM_MAP_COLUMNS);
    p->top = centred(g->map_row, VIEW_ROWS, MM_MAP_ROWS);
    for (i = 0; i < ENTRY_COUNT - 1 && !mm_owned(&g->progress, entries[i].kind);) ++i;
    p->item = i;
    memcpy(p->sprites, vdpSpriteCache, sizeof p->sprites);
    SYS_disableInts();
    VDP_loadTileSet(&pause_tiles, TILE_USER_INDEX, CPU);
    VDP_setWindowVPos(FALSE, PAUSE_ROW + PAUSE_ROWS);
    SYS_enableInts();
    draw_screen(p, g);
    fade_screen_in(p);
}

static void scroll_map(Pause *p, const Game *g, u16 held)
{
    s16 left = p->left, top = p->top;
    if (p->frame % SCROLL_FRAMES) return;
    if ((held & BUTTON_LEFT) && left > p->first_column) --left;
    if ((held & BUTTON_RIGHT) && left + VIEW_COLUMNS <= p->last_column) ++left;
    if ((held & BUTTON_UP) && top > p->first_row) --top;
    if ((held & BUTTON_DOWN) && top + VIEW_ROWS <= p->last_row) ++top;
    if (left == p->left && top == p->top) return;
    p->left = left; p->top = top;
    SYS_disableInts();
    draw_map_cells(p, g);
    SYS_enableInts();
}

/* The next item she has: up and down along a side, left and right to the closest row of the other one. */
static u16 next_entry(const Pause *p, const Game *g, u16 pressed)
{
    s16 i = p->item, best = p->item, distance = 99;
    bool left = p->item < LEFT_ENTRIES;
    if (pressed & (BUTTON_UP | BUTTON_DOWN)) {
        s16 step = pressed & BUTTON_UP ? -1 : 1;
        for (i += step; i >= (left ? 0 : LEFT_ENTRIES) && i < (left ? LEFT_ENTRIES : ENTRY_COUNT); i += step)
            if (mm_owned(&g->progress, entries[i].kind)) return i;
    } else if (pressed & (left ? BUTTON_RIGHT : BUTTON_LEFT)) {
        for (i = left ? LEFT_ENTRIES : 0; i < (left ? ENTRY_COUNT : LEFT_ENTRIES); ++i) {
            s16 rows = abs((s16)entries[i].row - (s16)entries[p->item].row);
            if (mm_owned(&g->progress, entries[i].kind) && rows < distance) { distance = rows; best = i; }
        }
    }
    return best;
}

/* The button glows as it is pressed; the color also has to be there for the fade that START begins. */
static void light(Pause *p, u16 key)
{
    static const u16 colors[2] = {LIT_KEY, LIT_START};
    p->lit = key;
    p->lit_frames = LIT_FRAMES;
    SYS_disableInts();
    PAL_setColors(PAL2 * 16 + PAUSE_GLOW_COLOR, &colors[key == PAUSE_KEY_START], 1, CPU);
    SYS_enableInts();
}

static void step_equipment(Pause *p, Game *g, u16 pressed)
{
    u16 item = next_entry(p, g, pressed);
    if (item != p->item) {
        p->item = item;
        p->frame = 0;
        XGM2_playPCMEx(select_sfx, sizeof(select_sfx), SOUND_PCM_CH3, 15, FALSE, FALSE);
    } else if ((pressed & (BUTTON_A | BUTTON_C)) && any_entry(g)) {
        mm_toggle(&g->progress, entries[item].kind);
        light(p, PAUSE_KEY_RIGHT);
        XGM2_playPCMEx(toggle_sfx, sizeof(toggle_sfx), SOUND_PCM_CH3, 15, FALSE, FALSE);
    } else {
        if (p->frame % BLINK_BIT) return;
        SYS_disableInts();
        draw_entry(p, g, item);
        SYS_enableInts();
        return;
    }
    SYS_disableInts();
    draw_equipment(p, g);
    SYS_enableInts();
}

bool pause_step(Pause *p, Game *g, u16 held, u16 pressed)
{
    game_music(g);
    if (pressed & BUTTON_START) {
        light(p, PAUSE_KEY_START); /* Until the screen is dark. */
        draw_sprites(p, g);
        return TRUE;
    }
    ++p->frame;
    if (++p->ticks == ARROW_CYCLE) p->ticks = 0;
    if (p->lit && !--p->lit_frames) p->lit = PAUSE_KEY_NONE;
    if (p->turning) {
        if (!p->lit) {
            p->turning = FALSE;
            p->screen = p->screen == PAUSE_MAP ? PAUSE_EQUIPMENT : PAUSE_MAP;
            p->frame = 0;
            draw_screen(p, g);
            return FALSE;
        }
    } else if (pressed & (BUTTON_B | BUTTON_X | BUTTON_Z)) {
        light(p, p->screen == PAUSE_MAP ? PAUSE_KEY_RIGHT : PAUSE_KEY_LEFT);
        p->turning = TRUE;
        XGM2_playPCMEx(map_sfx, sizeof(map_sfx), SOUND_PCM_CH2, 15, FALSE, FALSE);
    } else if (p->screen == PAUSE_MAP) scroll_map(p, g, held);
    else step_equipment(p, g, pressed);
    draw_sprites(p, g);
    return FALSE;
}

void pause_close(Pause *p, Game *g)
{
    fade_out(FADE_FRAMES);
    memcpy(vdpSpriteCache, p->sprites, sizeof p->sprites);
    VDP_updateSprites(PAUSE_SPRITES, DMA_QUEUE);
    game_resume(g, p->colors, PAUSE_TILES);
    water_hold(FALSE);
    fade_in(p->colors, FADE_FRAMES);
}

void pause_screen(Game *g)
{
    static Pause pause;
    u16 held = JOY_readJoypad(JOY_1), pressed = 0;
    pause_open(&pause, g);
    while (!pause_step(&pause, g, held, pressed)) {
        u16 buttons;
        SYS_doVBlankProcess();
        buttons = JOY_readJoypad(JOY_1);
        pressed = buttons & ~held;
        held = buttons;
    }
    pause_close(&pause, g);
    g->input.previous = held; /* What closed the screen is not a press in the game. */
}
