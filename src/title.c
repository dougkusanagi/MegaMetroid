#include "title.h"
#include "resources.h"
#include "title_art.h"

#define FADE_FRAMES 20
#define TEXT_COLUMNS 32
#define TITLE_MENU_ROW 23
/* The opening, in frames: the scene comes up, then the lettering, black at first as in the original, then the menu. */
#define SCENE_FADE 40
#define LETTERING_AT 50
#define LETTERING_FADE 24
#define MENU_AT (LETTERING_AT + LETTERING_FADE + 4)
#define GAME_OVER_ROW 9

#define TEXT_COLOR RGB24_TO_VDPCOLOR(0xFCFCFC)
#define SELECTED_COLOR RGB24_TO_VDPCOLOR(0xFCD824)

/* The font uses entry 1 for the box and 3 for the letters (scripts/build_hud.py). Over the scene, only the part of
   the box that touches a letter stays, as an outline. */
static void outline_font(void)
{
    u16 i, tile[16];
    s16 x, y, u, v;
    const u8 *font = (const u8 *)hud_font.tiles;
    for (i = 0; i < hud_font.numTile; ++i, font += 32) {
        u8 *out = (u8 *)tile;
        for (y = 0; y < 8; ++y) for (x = 0; x < 8; ++x) {
            u16 color = x & 1 ? font[y * 4 + (x >> 1)] & 15 : font[y * 4 + (x >> 1)] >> 4;
            if (color != 3) {
                color = 0;
                for (v = y - 1; v <= y + 1; ++v) for (u = x - 1; u <= x + 1; ++u)
                    if (u >= 0 && u < 8 && v >= 0 && v < 8 && (u & 1 ? font[v * 4 + (u >> 1)] & 15 : font[v * 4 + (u >> 1)] >> 4) == 3) color = 1;
            }
            out[y * 4 + (x >> 1)] = x & 1 ? out[y * 4 + (x >> 1)] | color : color << 4;
        }
        VDP_loadTileData((u32 *)tile, TILE_FONT_INDEX + i, 1, CPU);
    }
}

void screen_text(const char *text, u16 row, u16 palette)
{
    VDP_setTextPalette(palette);
    VDP_drawText(text, (TEXT_COLUMNS - strlen(text)) / 2, row);
}

static void draw_menu(const Menu *m)
{
    u16 i;
    SYS_disableInts();
    for (i = 0; i < m->count; ++i) screen_text(m->text[i], m->row + i * 2, i == m->selected ? PAL3 : PAL2);
    SYS_enableInts();
}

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

void screen_open(void)
{
    PAL_setColors(0, palette_black, 64, CPU);
    SYS_disableInts();
    VDP_setScreenWidth256();
    VDP_setScreenHeight224();
    screen_clear();
    VDP_setTextPlane(BG_A);
    VDP_setTextPriority(TRUE);
    VDP_loadFont(&hud_font, CPU);
    SYS_enableInts();
    JOY_init();
}

static struct { u16 frame; struct { u16 step, left; } parts[TITLE_PARTS]; } opening;

static void draw_part(u16 i, u16 step)
{
    const TitlePart *part = &title_parts[i];
    opening.parts[i].step = step;
    opening.parts[i].left = part->steps[step * 2 + 1];
    VDP_setTileMapDataRectEx(BG_B, &part->cells[part->steps[step * 2] * part->columns * part->rows], TILE_USER_INDEX,
                             part->x, part->y, part->columns, part->rows, part->columns, DMA_QUEUE_COPY);
}

static void draw_title_text(const Menu *m)
{
    draw_menu(m);
    SYS_disableInts();
    screen_text("PROJETO DE FA, NAO OFICIAL", 27, PAL2);
    SYS_enableInts();
}

/* A frame of the title. Returns whether the opening is over; until then the menu is not there to be used. */
bool title_step(const Menu *m)
{
    u16 i;
    for (i = 0; i < TITLE_PARTS; ++i)
        if (!--opening.parts[i].left)
            draw_part(i, opening.parts[i].step + 1 < title_parts[i].step_count ? opening.parts[i].step + 1 : 0);
    if (opening.frame > MENU_AT) return TRUE;
    if (opening.frame == LETTERING_AT) {
        SYS_disableInts();
        VDP_drawImageEx(BG_A, &title_lettering, TILE_ATTR_FULL(PAL1, FALSE, FALSE, FALSE, TILE_USER_INDEX + TITLE_TILES), 3, 1, FALSE, CPU);
        SYS_enableInts();
        PAL_fadeIn(16, 31, title_lettering.palette->data, LETTERING_FADE, TRUE);
    }
    if (opening.frame == MENU_AT) draw_title_text(m);
    return opening.frame++ == MENU_AT;
}

/* Goes straight to the menu, as a button does in the opening of the original. */
static void skip_opening(const Menu *m)
{
    u16 colors[64];
    if (opening.frame > MENU_AT) return;
    PAL_interruptFade();
    memcpy(colors, title_colors, sizeof colors);
    memcpy(&colors[16], title_lettering.palette->data, 16 * sizeof(u16));
    if (opening.frame <= LETTERING_AT) {
        SYS_disableInts();
        VDP_drawImageEx(BG_A, &title_lettering, TILE_ATTR_FULL(PAL1, FALSE, FALSE, FALSE, TILE_USER_INDEX + TITLE_TILES), 3, 1, FALSE, CPU);
        SYS_enableInts();
    }
    PAL_setColors(0, colors, 64, CPU);
    draw_title_text(m);
    opening.frame = MENU_AT + 1;
}

void title_open(Menu *m, bool can_continue)
{
    u16 i;
    *m = can_continue ? (Menu){{"CONTINUAR", "NOVO JOGO", "TESTE DE SOM"}, 3, 0, TITLE_MENU_ROW - 2} :
                        (Menu){{"NOVO JOGO", "TESTE DE SOM"}, 2, 0, TITLE_MENU_ROW};
    screen_open();
    SYS_disableInts();
    outline_font();
    VDP_loadTileSet(&title_scene, TILE_USER_INDEX, CPU);
    VDP_setTileMapDataRectEx(BG_B, title_map, TILE_USER_INDEX, 0, 0, 32, 28, 32, CPU);
    SYS_enableInts();
    opening.frame = 0;
    for (i = 0; i < TITLE_PARTS; ++i) draw_part(i, 0);
    XGM2_playPCMEx(music_title_loop, sizeof(music_title_loop), SOUND_PCM_CH1, 15, TRUE, TRUE);
    PAL_fadeIn(0, 63, title_colors, SCENE_FADE, TRUE);
}

void game_over_open(Menu *m, bool can_continue)
{
    u16 colors[64];
    *m = (Menu){{can_continue ? "CONTINUAR DO ULTIMO SAVE" : "RECOMECAR DO INICIO", "VOLTAR AO TITULO"}, 2, 0, GAME_OVER_ROW + 5};
    screen_open();
    memset(colors, 0, sizeof colors);
    SYS_disableInts();
    screen_text("FIM DE JOGO", GAME_OVER_ROW, PAL2);
    SYS_enableInts();
    colors[32 + 3] = TEXT_COLOR;
    colors[48 + 3] = SELECTED_COLOR;
    draw_menu(m);
    PAL_fadeInAll(colors, FADE_FRAMES, FALSE);
}

int menu_step(Menu *m, u16 pressed)
{
    if (pressed & (BUTTON_START | BUTTON_A | BUTTON_C)) {
        XGM2_playPCMEx(item_sfx, sizeof(item_sfx), SOUND_PCM_CH2, 15, FALSE, FALSE);
        return m->selected;
    }
    if (m->count > 1 && (pressed & (BUTTON_UP | BUTTON_DOWN))) {
        if (pressed & BUTTON_UP) m->selected = m->selected ? m->selected - 1 : m->count - 1;
        else m->selected = m->selected + 1 < m->count ? m->selected + 1 : 0;
        XGM2_playPCMEx(select_sfx, sizeof(select_sfx), SOUND_PCM_CH3, 15, FALSE, FALSE);
        draw_menu(m);
    }
    return -1;
}

void screen_close(void)
{
    PAL_fadeOutAll(FADE_FRAMES, FALSE);
    XGM2_stopPCM(SOUND_PCM_CH1);
    SYS_disableInts();
    screen_clear();
    SYS_enableInts();
}

static int run(Menu *m, bool title)
{
    u16 held = 0xFFFF; /* What is already down when the screen opens does not count. */
    int choice = -1;
    while (choice < 0) {
        u16 buttons;
        SYS_doVBlankProcess();
        buttons = JOY_readJoypad(JOY_1);
        if (!title || title_step(m)) choice = menu_step(m, buttons & ~held);
        else if (buttons & ~held & (BUTTON_START | BUTTON_A | BUTTON_B | BUTTON_C)) skip_opening(m);
        held = buttons;
    }
    screen_close();
    return choice;
}

TitleChoice title_screen(bool can_continue)
{
    Menu menu;
    title_open(&menu, can_continue);
    return run(&menu, TRUE) + (can_continue ? 0 : 1); /* Without a save the menu has no first item. */
}

bool game_over_screen(bool can_continue)
{
    Menu menu;
    game_over_open(&menu, can_continue);
    return run(&menu, FALSE) == 0;
}
