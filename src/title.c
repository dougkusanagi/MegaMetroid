#include "title.h"
#include "resources.h"

#define FADE_FRAMES 20
#define TEXT_COLUMNS 32
#define TITLE_MENU_ROW 22
#define GAME_OVER_ROW 9

/* The opaque font uses entry 1 for the box and 3 for the letters (scripts/build_hud.py). */
static void text_palette(u16 *bank, u16 color)
{
    memset(bank, 0, 16 * sizeof *bank);
    bank[3] = color;
}

static void put_text(const char *text, u16 row, u16 palette)
{
    VDP_setTextPalette(palette);
    VDP_drawText(text, (TEXT_COLUMNS - strlen(text)) / 2, row);
}

static void draw_menu(const Menu *m)
{
    u16 i;
    SYS_disableInts();
    for (i = 0; i < m->count; ++i) put_text(m->text[i], m->row + i * 2, i == m->selected ? PAL3 : PAL2);
    SYS_enableInts();
}

static void clear_planes(void)
{
    VDP_setWindowVPos(FALSE, 0);
    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);
    VDP_setHorizontalScroll(BG_A, 0);
    VDP_setHorizontalScroll(BG_B, 0);
    VDP_setVerticalScroll(BG_A, 0);
    VDP_setVerticalScroll(BG_B, 0);
}

static void prepare(void)
{
    PAL_setColors(0, palette_black, 64, CPU);
    SYS_disableInts();
    VDP_setScreenWidth256();
    VDP_setScreenHeight224();
    clear_planes();
    VDP_setTextPlane(BG_A);
    VDP_setTextPriority(TRUE);
    VDP_loadFont(&hud_font, CPU);
    SYS_enableInts();
    JOY_init();
}

static void show(const Menu *m, u16 *colors)
{
    text_palette(&colors[32], RGB24_TO_VDPCOLOR(0xFCFCFC));
    text_palette(&colors[48], RGB24_TO_VDPCOLOR(0xFCD824));
    draw_menu(m);
    PAL_fadeInAll(colors, FADE_FRAMES, FALSE);
}

void title_open(Menu *m, bool can_continue)
{
    u16 colors[64], tile = TILE_USER_INDEX;
    *m = (Menu){{can_continue ? "CONTINUAR" : "NOVO JOGO", "NOVO JOGO"}, can_continue ? 2 : 1, 0, TITLE_MENU_ROW};
    prepare();
    SYS_disableInts();
    VDP_drawImageEx(BG_B, &title_background, TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, tile), 0, 0, FALSE, CPU);
    tile += title_background.tileset->numTile;
    VDP_drawImageEx(BG_A, &title_lettering, TILE_ATTR_FULL(PAL1, FALSE, FALSE, FALSE, tile), 3, 1, FALSE, CPU);
    /* A black panel, from the font's blank, keeps the menu readable over the pipes. */
    VDP_fillTileMapRect(BG_A, TILE_ATTR_FULL(PAL2, TRUE, FALSE, FALSE, TILE_FONT_INDEX), 10, TITLE_MENU_ROW - 1, 11, m->count * 2 + 1);
    put_text("PROJETO DE FA, NAO OFICIAL", 27, PAL2);
    SYS_enableInts();
    memcpy(&colors[0], title_background.palette->data, 16 * sizeof(u16));
    memcpy(&colors[16], title_lettering.palette->data, 16 * sizeof(u16));
    show(m, colors);
}

void game_over_open(Menu *m, bool can_continue)
{
    u16 colors[64];
    *m = (Menu){{can_continue ? "CONTINUAR DO ULTIMO SAVE" : "RECOMECAR DO INICIO", "VOLTAR AO TITULO"}, 2, 0, GAME_OVER_ROW + 5};
    prepare();
    memset(colors, 0, sizeof colors);
    SYS_disableInts();
    put_text("FIM DE JOGO", GAME_OVER_ROW, PAL2);
    SYS_enableInts();
    show(m, colors);
}

int menu_step(Menu *m, u16 pressed)
{
    if (pressed & (BUTTON_START | BUTTON_A | BUTTON_C)) {
        XGM2_playPCMEx(item_sfx, sizeof(item_sfx), SOUND_PCM_CH2, 15, FALSE, FALSE);
        return m->selected;
    }
    if (m->count > 1 && (pressed & (BUTTON_UP | BUTTON_DOWN))) {
        m->selected = !m->selected;
        XGM2_playPCMEx(select_sfx, sizeof(select_sfx), SOUND_PCM_CH3, 15, FALSE, FALSE);
        draw_menu(m);
    }
    return -1;
}

void screen_close(void)
{
    PAL_fadeOutAll(FADE_FRAMES, FALSE);
    SYS_disableInts();
    clear_planes();
    SYS_enableInts();
}

static int run(Menu *m)
{
    u16 held = 0xFFFF; /* What is already down when the screen opens does not count. */
    int choice = -1;
    while (choice < 0) {
        u16 buttons;
        SYS_doVBlankProcess();
        buttons = JOY_readJoypad(JOY_1);
        choice = menu_step(m, buttons & ~held);
        held = buttons;
    }
    screen_close();
    return choice;
}

bool title_screen(bool can_continue)
{
    Menu menu;
    title_open(&menu, can_continue);
    return run(&menu) == 0 && can_continue;
}

bool game_over_screen(bool can_continue)
{
    Menu menu;
    game_over_open(&menu, can_continue);
    return run(&menu) == 0;
}
