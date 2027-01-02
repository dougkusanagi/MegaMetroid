#include "menu.h"
#include "music.h"
#include "resources.h"

#define FONT_TILE (TILE_USER_INDEX + MENU_BACKDROP_TILES + MENU_SPRITE_TILES)
#define SPRITE_TILE (TILE_USER_INDEX + MENU_BACKDROP_TILES)
#define LETTERS (MENU_LAST - MENU_FIRST + 1)
#define CURSOR_TICKS 8 /* Each drawing of the missile, measured in the original. */
#define ITEM_X 14
#define ITEM_COLUMN 4
#define ITEM_ROWS 4

/* Hardware sprites, the ones in front first. */
enum { CURSOR, SHINE, HELMETS, SPRITES = HELMETS + 3 };
static u16 font_tile, ticks;
static s16 cursor_x, cursor_y;

void screen_clear(void)
{
    VDP_setWindowVPos(FALSE, 0);
    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);
    VDP_setHorizontalScroll(BG_A, 0);
    VDP_setHorizontalScroll(BG_B, 0);
    VDP_setVerticalScroll(BG_A, 0);
    VDP_setVerticalScroll(BG_B, 0);
}

static void hide_sprites(void)
{
    u16 i;
    for (i = 0; i < SPRITES; ++i) VDP_setSpriteFull(i, -32, -32, SPRITE_SIZE(1, 1), 0, i + 1 < SPRITES ? i + 1 : 0);
}

void screen_open(void)
{
    PAL_setColors(0, palette_black, 64, CPU);
    SYS_disableInts();
    VDP_setScreenWidth256();
    VDP_setScreenHeight224();
    screen_clear();
    hide_sprites();
    VDP_updateSprites(SPRITES, CPU);
    SYS_enableInts();
    JOY_init();
}

void screen_close(bool keep_music)
{
    PAL_fadeOutAll(MENU_FADE_FRAMES, FALSE);
    if (!keep_music) music_stop();
    SYS_disableInts();
    screen_clear();
    VDP_resetSprites();
    VDP_updateSprites(1, CPU);
    SYS_enableInts();
}

void menu_load_font(u16 tile)
{
    font_tile = tile;
    VDP_loadTileSet(&menu_font, tile, CPU);
}

/* The next letter of a text and its mark, if any: a tile of the font, or 0. */
static char next_letter(const char **text, u16 *mark)
{
    static const struct { u8 code; char letter; u8 mark; } accents[] = {
        {0x81, 'A', MENU_ACUTE}, {0x82, 'A', MENU_CIRCUMFLEX}, {0x83, 'A', MENU_TILDE}, {0x87, 'C', MENU_CEDILLA},
        {0x89, 'E', MENU_ACUTE}, {0x8A, 'E', MENU_CIRCUMFLEX}, {0x8D, 'I', MENU_ACUTE}, {0x93, 'O', MENU_ACUTE},
        {0x94, 'O', MENU_CIRCUMFLEX}, {0x95, 'O', MENU_TILDE}, {0x9A, 'U', MENU_ACUTE}
    };
    u8 c = *(*text)++;
    u16 i;
    *mark = 0;
    if (c != 0xC3) return c >= MENU_FIRST && c <= MENU_LAST ? c : MENU_FIRST;
    c = *(*text)++;
    for (i = 0; i < sizeof(accents) / sizeof(accents[0]); ++i)
        if (accents[i].code == c) { *mark = accents[i].mark; return accents[i].letter; }
    return MENU_FIRST;
}

u16 menu_length(const char *text)
{
    u16 length = 0;
    for (; *text; ++text) if ((*text & 0xC0) != 0x80) ++length;
    return length;
}

static void put(u16 tile, u16 x, u16 y, u16 palette)
{
    VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(palette, FALSE, FALSE, FALSE, font_tile + tile), x, y);
}

static void write(const char *text, u16 x, u16 y, u16 palette, bool big)
{
    SYS_disableInts();
    for (; *text; ++x) {
        u16 mark, letter = next_letter(&text, &mark) - MENU_FIRST;
        if (big) {
            put(MENU_BIG + letter * 2, x, y, palette);
            put(MENU_BIG + letter * 2 + 1, x, y + 1, palette);
        } else put(MENU_SMALL + letter, x, y, palette);
        if (mark) put(mark, x, mark == MENU_CEDILLA ? y + 1 + big : y - 1, palette);
    }
    SYS_enableInts();
}

void menu_text(const char *text, u16 x, u16 y, u16 palette) { write(text, x, y, palette, FALSE); }
void menu_text_big(const char *text, u16 x, u16 y, u16 palette) { write(text, x, y, palette, TRUE); }
void menu_text_centred(const char *text, u16 y, u16 palette) { menu_text(text, (32 - menu_length(text)) / 2, y, palette); }

void menu_tile(u16 tile, u16 x, u16 y)
{
    SYS_disableInts();
    put(tile, x, y, PAL0);
    SYS_enableInts();
}

void menu_clear(u16 row, u16 rows)
{
    SYS_disableInts();
    VDP_clearTileMapRect(BG_A, 0, row, 32, rows);
    SYS_enableInts();
}

/* Each piece of the frame has a line to the outside only, so it is drawn as the original does, piece by piece. */
static void draw_heading(const char *text)
{
    u16 length = menu_length(text), left = (32 - length) / 2 - 2, right = left + length + 3, x;
    const u16 base = TILE_ATTR_FULL(PAL2, FALSE, FALSE, FALSE, SPRITE_TILE);
    for (x = left + 1; x < right; ++x) {
        VDP_setTileMapXY(BG_A, base + MENU_SPRITE_ACROSS, x, 0);
        VDP_setTileMapXY(BG_A, base + MENU_SPRITE_ACROSS, x, 3);
    }
    for (x = 1; x < 3; ++x) {
        VDP_setTileMapXY(BG_A, base + MENU_SPRITE_DOWN, left, x);
        VDP_setTileMapXY(BG_A, base + MENU_SPRITE_DOWN, right, x);
    }
    VDP_setTileMapXY(BG_A, base + MENU_SPRITE_TOP_LEFT, left, 0);
    VDP_setTileMapXY(BG_A, base + MENU_SPRITE_TOP_RIGHT, right, 0);
    VDP_setTileMapXY(BG_A, base + MENU_SPRITE_BOTTOM_LEFT, left, 3);
    VDP_setTileMapXY(BG_A, base + MENU_SPRITE_BOTTOM_RIGHT, right, 3);
    menu_text_big(text, left + 2, 1, PAL0);
}

void menu_open(const char *heading)
{
    screen_open();
    SYS_disableInts();
    VDP_loadTileSet(&menu_backdrop, TILE_USER_INDEX, CPU);
    VDP_loadTileSet(&menu_sprites, SPRITE_TILE, CPU);
    menu_load_font(FONT_TILE);
    VDP_setTileMapDataRectEx(BG_B, menu_backdrop_map, TILE_ATTR_FULL(PAL1, FALSE, FALSE, FALSE, TILE_USER_INDEX), 0, 0, 32, 28, 32, CPU);
    draw_heading(heading);
    SYS_enableInts();
    ticks = 0;
}

void menu_show(void)
{
    menu_animate();
    PAL_fadeInAll(menu_colors, MENU_FADE_FRAMES, TRUE);
}

void menu_cursor(s16 x, s16 y) { cursor_x = x; cursor_y = y; }

void menu_helmet(u16 i, s16 x, s16 y, u16 look)
{
    VDP_setSpriteFull(HELMETS + i, x, y, SPRITE_SIZE(3, 3), TILE_ATTR_FULL(PAL2, FALSE, FALSE, FALSE,
                      SPRITE_TILE + MENU_SPRITE_HELMET + look * 9), HELMETS + i + 1 < SPRITES ? HELMETS + i + 1 : 0);
}

void menu_shine(s16 x, s16 y, u16 step)
{
    if (step >= MENU_SHINES) { VDP_setSpritePosition(SHINE, -32, -32); return; }
    VDP_setSpriteFull(SHINE, x, y, SPRITE_SIZE(2, 1), TILE_ATTR_FULL(PAL2, FALSE, FALSE, FALSE, SPRITE_TILE + MENU_SPRITE_SHINE + step * 2), SHINE + 1);
}

void menu_animate(void)
{
    VDP_setSpriteFull(CURSOR, cursor_x, cursor_y, SPRITE_SIZE(2, 1), TILE_ATTR_FULL(PAL2, FALSE, FALSE, FALSE,
                      SPRITE_TILE + MENU_SPRITE_MISSILE + (ticks++ / CURSOR_TICKS & 3) * 2), CURSOR + 1);
    VDP_updateSprites(SPRITES, DMA_QUEUE);
}

void menu_sound_move(void) { XGM2_playPCMEx(select_sfx, sizeof(select_sfx), SOUND_PCM_CH3, 15, FALSE, FALSE); }
void menu_sound_choose(void) { XGM2_playPCMEx(item_sfx, sizeof(item_sfx), SOUND_PCM_CH2, 15, FALSE, FALSE); }

static void point(const Menu *m) { menu_cursor(ITEM_X, (m->row + m->selected * ITEM_ROWS) * 8 + 4); }

void menu_draw(const Menu *m)
{
    u16 i;
    for (i = 0; i < m->count; ++i) menu_text_big(m->text[i], ITEM_COLUMN, m->row + i * ITEM_ROWS, PAL0);
    point(m);
}

int menu_step(Menu *m, u16 pressed)
{
    int choice = -1;
    if (pressed & (BUTTON_START | BUTTON_A | BUTTON_C)) {
        menu_sound_choose();
        choice = m->selected;
    } else if (m->count > 1 && (pressed & (BUTTON_UP | BUTTON_DOWN))) {
        if (pressed & BUTTON_UP) m->selected = m->selected ? m->selected - 1 : m->count - 1;
        else m->selected = m->selected + 1 < m->count ? m->selected + 1 : 0;
        menu_sound_move();
        point(m);
    }
    menu_animate();
    return choice;
}
