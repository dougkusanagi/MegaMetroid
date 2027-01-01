#include "opening.h"
#include "opening_art.h"
#include "menu.h"
#include "resources.h"
#include "far_music.h"
#include "title_art.h"

#define FONT_TILE (TILE_FONT_INDEX - MENU_FONT_TILES) /* Out of the way of every picture. */
#define TEXT_ROW 13
#define LETTER_FRAMES 6 /* Our lines are longer than the ones of the original: it takes 8. */
#define MUSIC_LEAD 36   /* The music starts first, in the dark, as in the original; then comes the first letter. */
#define MUSIC_FRAMES 1450 /* No longer than it lasts: only then it is worth asking the driver. */
#define VIEW_COLUMNS 32
#define VIEW_ROWS 28
#define PLANE_COLUMNS 64
#define PLANE_ROWS 32
#define AHEAD 2 /* Frames: a line of the map is sent before it comes into view. */

_Static_assert(TILE_USER_INDEX + OPENING_SCREEN_TILES <= OPENING_LAST_TILE, "The two screens of the way back overlap");
_Static_assert(TILE_USER_INDEX + TITLE_TILES <= OPENING_LAST_TILE, "The title does not fit beside the last screen");
_Static_assert((OPENING_BLOCK_BYTES + 1) / 2 + OPENING_CHUNK_TILES * 16 <= 4096, "A block does not fit the DMA buffer");

/* Each lasts as long as the one of the original in its place. */
static const struct { const char *text; u16 frames; } lines[OPENING_PASSES + 1] = {
    {"2026", 70}, {"PROJETO DE FÃ", 101}, {"APRESENTA", 100}, {"MEGA METROID", 182}
};

/* Even stages are lines of text; odd ones, the picture that follows. */
static struct { u16 stage, frame, clock, column, edge, screen, left; const char *letter; } opening;

static const u8 *block_data(u16 block) { return &opening_blocks[opening_offsets[block]]; }

/* Each bit of a mask tells whether a line of the tile is the next one stored or the one above again. */
static void unpack_lines(const u8 *mask, const u32 *line, u32 *out, u16 count)
{
    u16 bits;
    u32 above = 0;
    --count;
    __asm__ volatile (
        "1: move.b (%0)+, %4\n"
        ".rept 8\n"
        "add.b %4, %4\n"
        "bcc.s 2f\n"
        "move.l (%1)+, %5\n"
        "2: move.l %5, (%2)+\n"
        ".endr\n"
        "dbra %3, 1b\n"
        : "+a"(mask), "+a"(line), "+a"(out), "+d"(count), "=&d"(bits), "+d"(above) : : "cc", "memory");
}

static void send_tiles(u16 block, u16 tile)
{
    u16 count = opening_tiles[block];
    u32 *out = DMA_allocateAndQueueDma(DMA_VRAM, tile * TILE_SIZE, count * (TILE_SIZE / 2), 2);
    u8 *mask = DMA_allocateTemp((OPENING_BLOCK_BYTES + 1) / 2);
    if (!out || !mask) return;
    lz4w_unpack(block_data(block), mask);
    unpack_lines(mask, (const u32 *)(mask + ((count + 1) & ~1)), out, count);
}

static void place(const OpeningPass *pass, u16 frame, s16 *x, s16 *y)
{
    s16 moved = (frame * 3 + 1) / 2;
    *x = pass->x + pass->dx * moved;
    *y = pass->y + pass->dy * moved;
}

static void draw_column(const OpeningPass *pass, u16 column)
{
    u16 y;
    const u16 *cell = &pass->cells[column];
    if (column >= pass->columns) return;
    for (y = 0; y < VIEW_ROWS; ++y, cell += pass->columns)
        VDP_setTileMapXY(BG_B, *cell + TILE_USER_INDEX, column & (PLANE_COLUMNS - 1), y);
}

static void draw_row(const OpeningPass *pass, u16 row)
{
    u16 x;
    const u16 *cell = &pass->cells[row * pass->columns];
    if (row >= pass->rows) return;
    for (x = 0; x < VIEW_COLUMNS; ++x) VDP_setTileMapXY(BG_B, *cell++ + TILE_USER_INDEX, x, row & (PLANE_ROWS - 1));
}

/* The column or the row that comes in at this frame, on the side the picture goes to. */
static u16 entering(const OpeningPass *pass, u16 frame)
{
    s16 x, y;
    place(pass, frame, &x, &y);
    if (pass->dx) return pass->dx < 0 ? x >> 3 : (x + 255) >> 3;
    return pass->dy < 0 ? y >> 3 : (y + 223) >> 3;
}

/* While the line of text is on: a block of tiles a frame and then the first view of the map. */
static void prepare_pass(const OpeningPass *pass, u16 frame)
{
    if (frame < pass->blocks) send_tiles(pass->first_block + frame, TILE_USER_INDEX + frame * OPENING_CHUNK_TILES);
    else if (frame == pass->blocks) {
        u16 i;
        SYS_disableInts();
        VDP_clearPlane(BG_B, TRUE);
        if (pass->dx) for (i = 0; i <= VIEW_COLUMNS; ++i) draw_column(pass, (pass->x >> 3) + i);
        else for (i = 0; i <= VIEW_ROWS; ++i) draw_row(pass, (pass->y >> 3) + i);
        SYS_enableInts();
        opening.edge = entering(pass, 0);
    }
}

static void show_pass(const OpeningPass *pass, u16 frame)
{
    s16 x, y;
    u16 edge = entering(pass, frame + AHEAD);
    place(pass, frame, &x, &y);
    VDP_setHorizontalScroll(BG_B, -x);
    VDP_setVerticalScroll(BG_B, y);
    PAL_setColors(0, pass->colors[frame & 1], 16, CPU);
    if (edge == opening.edge) return;
    opening.edge = edge;
    SYS_disableInts();
    if (pass->dx) draw_column(pass, edge);
    else draw_row(pass, edge);
    SYS_enableInts();
}

/* The words of a map get their tiles in VRAM: the ones with the sign take the next one each. In C it nearly filled the frame. */
static void number_cells(u16 *cell, u16 tile)
{
    u16 word, count = VIEW_ROWS * VIEW_COLUMNS - 1, next = tile + 1 - OPENING_NEXT_TILE;
    __asm__ volatile (
        "1: move.w (%0), %1\n"
        "bmi.s 2f\n"
        "add.w %4, %1\n"
        "move.w %1, (%0)+\n"
        "dbra %2, 1b\n"
        "bra.s 3f\n"
        "2: add.w %3, %1\n"
        "addq.w #1, %3\n"
        "move.w %1, (%0)+\n"
        "dbra %2, 1b\n"
        "3:\n"
        : "+a"(cell), "=&d"(word), "+d"(count), "+d"(next) : "d"(tile) : "cc", "memory");
}

/* The screens take turns in two places of VRAM and in the two halves of the plane; the last one goes to the second. */
static u16 second_place(u16 screen) { return (OPENING_SCREENS - 1 - screen) & 1 ? 0 : 1; }

static void prepare_screen(u16 screen, u16 frame)
{
    u16 block = opening_screens[screen] + frame, tile = second_place(screen) ? OPENING_LAST_TILE : TILE_USER_INDEX;
    if (block >= opening_screens[screen + 1]) return;
    if (!frame) {
        /* Its columns go straight from the DMA buffer. */
        u16 *cells = DMA_allocateTemp(VIEW_ROWS * VIEW_COLUMNS), i;
        u16 at = VDP_getPlaneAddress(BG_B, second_place(screen) ? OPENING_COLUMN : 0, 0);
        if (!cells) return;
        lz4w_unpack(block_data(block), (u8 *)cells);
        number_cells(cells, tile);
        for (i = 0; i < VIEW_COLUMNS; ++i, cells += VIEW_ROWS, at += 2)
            DMA_queueDmaFast(DMA_VRAM, cells, at, VIEW_ROWS, PLANE_COLUMNS * 2);
    } else send_tiles(block, tile + (frame - 1) * OPENING_CHUNK_TILES);
}

static bool show_screens(u16 frame)
{
    u16 screen = opening.screen, shown = opening_stays[screen] - opening.left;
    if (!shown) VDP_setHorizontalScroll(BG_B, second_place(screen) ? -OPENING_COLUMN * 8 : 0);
    if (!frame) {
        VDP_setVerticalScroll(BG_B, 0);
        PAL_setColors(0, title_colors, 16, CPU);
        PAL_setColors(32, &title_colors[32], 32, CPU);
    }
    if (screen + 1 < OPENING_SCREENS) prepare_screen(screen + 1, shown);
    if (--opening.left) return TRUE;
    if (screen + 1 == OPENING_SCREENS) return FALSE;
    opening.left = opening_stays[++opening.screen];
    return TRUE;
}

/* Nothing of the last picture stays: its colors go before its tiles do. */
static void start_line(u16 line)
{
    static const u16 red[4] = {0, 0, 0, RGB3_3_3_TO_VDPCOLOR(7, 0, 0)}; /* Of the letters; their shadow is black. */
    PAL_setColors(0, palette_black, 16, CPU);
    PAL_setColors(16, red, 4, CPU);
    opening.letter = lines[line].text;
    opening.column = (VIEW_COLUMNS - menu_length(opening.letter)) / 2;
}

static void type_letter(void)
{
    char letter[3] = {0};
    if (!*opening.letter) return;
    letter[0] = *opening.letter++;
    if ((*opening.letter & 0xC0) == 0x80) letter[1] = *opening.letter++;
    menu_text_big(letter, opening.column++, TEXT_ROW, PAL1);
}

void opening_open(void)
{
    memset(&opening, 0, sizeof opening);
    opening.left = opening_stays[0];
    SYS_disableInts();
    menu_load_font(FONT_TILE);
    SYS_enableInts();
    XGM2_stopPCM(SOUND_PCM_CH1);
}

bool opening_step(void)
{
    u16 which = opening.stage / 2, frame;
    bool go_on;
    if (!opening.clock)
        XGM2_playPCMEx(music_title_intro, sizeof(music_title_intro), SOUND_PCM_CH1, 15, TRUE, FALSE);
    if (opening.clock++ < MUSIC_LEAD) return TRUE;
    frame = opening.frame++;
    if (opening.stage & 1) {
        if (which < OPENING_PASSES) show_pass(&opening_passes[which], frame);
        go_on = which < OPENING_PASSES ? opening.frame < opening_passes[which].frames : show_screens(frame);
    } else {
        if (!frame) start_line(which);
        if (which < OPENING_PASSES) prepare_pass(&opening_passes[which], frame);
        else {
            /* The rest of the last pass goes too, as both halves of the plane are used from here on. */
            if (!frame) { SYS_disableInts(); VDP_clearPlane(BG_B, TRUE); SYS_enableInts(); }
            else prepare_screen(0, frame - 1);
        }
        if (frame % LETTER_FRAMES == 0) type_letter();
        go_on = opening.frame < lines[which].frames;
        if (!go_on) menu_clear(TEXT_ROW - 1, 4);
    }
    if (!go_on) { ++opening.stage; opening.frame = 0; }
    return go_on || opening.stage < (OPENING_PASSES + 1) * 2;
}

/* Asked only when it can be over: the driver of the sound takes its time to answer. It ends when the title is already there. */
bool opening_music_over(void)
{
    return opening.clock > MUSIC_FRAMES && !XGM2_isPlayingPCM(SOUND_PCM_CH1_MSK);
}
