#include "title.h"
#include "resources.h"
#include "title_art.h"
#include "opening.h"

/* Without the opening, in frames: the scene comes up, then the lettering, black at first as in the original, then the text. */
#define SCENE_FADE 40
#define LETTERING_AT 50
#define LETTERING_FADE 24
#define TEXT_AT (LETTERING_AT + LETTERING_FADE + 4)
#define START_ROW 23
#define NOTICE_ROW 26
#define BLINK_FRAMES 32 /* On, and then off. */
#define GAME_OVER_ROW 11
#define LETTERING_TILE (TILE_USER_INDEX + TITLE_TILES)
#define FONT_TILE (LETTERING_TILE + title_lettering.tileset->numTile)
#define TILES_A_FRAME 150 /* What a VBlank can take. */
/* After the opening: the tiles of the title, some a frame, then its map, and then the letters over the last screen. */
#define SCENE_PARTS ((TITLE_TILES + TILES_A_FRAME - 1) / TILES_A_FRAME)

enum { OPENING, ARRIVING, TITLE };
/* music: the quiet part of it is still to end. */
static struct { u16 stage, frame, music; struct { u16 step, left; } parts[TITLE_PARTS]; } opening;

static void draw_part(u16 i, u16 step)
{
    const TitlePart *part = &title_parts[i];
    opening.parts[i].step = step;
    opening.parts[i].left = part->steps[step * 2 + 1];
    VDP_setTileMapDataRectEx(BG_B, &part->cells[part->steps[step * 2] * part->columns * part->rows], TILE_USER_INDEX,
                             part->x, part->y, part->columns, part->rows, part->columns, DMA_QUEUE_COPY);
}

static void draw_lettering(void)
{
    SYS_disableInts();
    VDP_drawImageEx(BG_A, &title_lettering, TILE_ATTR_FULL(PAL1, FALSE, FALSE, FALSE, LETTERING_TILE), 3, 1, FALSE, CPU);
    SYS_enableInts();
}

static void draw_start(bool shown)
{
    const char *prompt = "APERTE START";
    if (shown) menu_text_big(prompt, (32 - menu_length(prompt)) / 2, START_ROW, PAL2);
    else menu_clear(START_ROW, 2);
}

static void draw_title_text(void)
{
    draw_start(TRUE);
    SYS_disableInts();
    VDP_drawImageEx(BG_A, &title_notice, TILE_ATTR_FULL(PAL2, FALSE, FALSE, FALSE, FONT_TILE + MENU_FONT_TILES),
                    (32 - title_notice.tilemap->w) / 2, NOTICE_ROW, FALSE, CPU);
    SYS_enableInts();
}

static void play_loop(void) { XGM2_playPCMEx(music_title_loop, sizeof(music_title_loop), SOUND_PCM_CH1, 15, TRUE, TRUE); }

static void draw_scene(void)
{
    u16 i;
    SYS_disableInts();
    VDP_setTileMapDataRectEx(BG_B, title_map, TILE_USER_INDEX, 0, 0, 32, 28, 32, CPU);
    SYS_enableInts();
    for (i = 0; i < TITLE_PARTS; ++i) draw_part(i, 0);
}

/* The last screen of the opening is this scene: it stays until the title is ready beside it. */
static void arrive(void)
{
    u16 part = opening.frame++, first = part * TILES_A_FRAME;
    if (part < SCENE_PARTS)
        VDP_loadTileData(title_scene.tiles + first * (TILE_SIZE / 4), TILE_USER_INDEX + first,
                         TITLE_TILES - first < TILES_A_FRAME ? TITLE_TILES - first : TILES_A_FRAME, DMA_QUEUE);
    else if (part == SCENE_PARTS) draw_scene();
    else {
        VDP_setHorizontalScroll(BG_B, 0);
        PAL_setColors(16, palette_black, 16, CPU);
        SYS_disableInts();
        menu_load_font(FONT_TILE);
        SYS_enableInts();
        opening.stage = TITLE;
        opening.frame = LETTERING_AT;
    }
}

bool title_step(void)
{
    u16 i;
    if (opening.music && opening_music_over()) { play_loop(); opening.music = FALSE; }
    if (opening.stage == OPENING) {
        if (!opening_step()) { opening.stage = ARRIVING; opening.frame = 0; }
        return FALSE;
    }
    if (opening.stage == ARRIVING) { arrive(); return FALSE; }
    for (i = 0; i < TITLE_PARTS; ++i)
        if (!--opening.parts[i].left)
            draw_part(i, opening.parts[i].step + 1 < title_parts[i].step_count ? opening.parts[i].step + 1 : 0);
    if (opening.frame > TEXT_AT) {
        u16 blink = (opening.frame++ - TEXT_AT) % (BLINK_FRAMES * 2);
        if (opening.frame > TEXT_AT + BLINK_FRAMES * 2) opening.frame -= BLINK_FRAMES * 2;
        if (!(blink % BLINK_FRAMES)) draw_start(!blink);
        return TRUE;
    }
    if (opening.frame == LETTERING_AT) {
        draw_lettering();
        PAL_fadeIn(16, 31, title_lettering.palette->data, LETTERING_FADE, TRUE);
    }
    if (opening.frame == TEXT_AT) {
        draw_title_text();
        /* Who leaves from here on goes to where the save is read, which hides the quiet part (ADR 0016). */
        if (opening.music) play_loop();
        opening.music = FALSE;
    }
    return opening.frame++ == TEXT_AT;
}

static void load_title(void)
{
    SYS_disableInts();
    menu_load_font(FONT_TILE);
    VDP_loadTileSet(&title_scene, TILE_USER_INDEX, CPU);
    SYS_enableInts();
    draw_scene();
    opening.stage = TITLE;
    opening.frame = 0;
}

/* Goes straight to the end, as a button does in the opening of the original. */
void title_skip(void)
{
    u16 colors[64];
    PAL_interruptFade();
    if (opening.stage != TITLE) {
        screen_open();
        load_title();
        play_loop();
        opening.music = FALSE;
    }
    memcpy(colors, title_colors, sizeof colors);
    memcpy(&colors[16], title_lettering.palette->data, 16 * sizeof(u16));
    if (opening.frame <= LETTERING_AT) draw_lettering();
    PAL_setColors(0, colors, 64, CPU);
    draw_title_text();
    opening.frame = TEXT_AT + 1;
}

void title_open(bool from_start)
{
    screen_open();
    if (from_start) {
        opening_open();
        opening.stage = OPENING;
        opening.music = TRUE;
        return;
    }
    load_title();
    if (!XGM2_isPlayingPCM(SOUND_PCM_CH1_MSK)) play_loop();
    PAL_fadeIn(0, 63, title_colors, SCENE_FADE, TRUE);
}

void title_screen(bool from_start)
{
    u16 held = 0xFFFF; /* What is already down when the screen opens does not count. */
    bool leave = FALSE;
    title_open(from_start);
    while (!leave) {
        u16 buttons;
        bool pressed;
        SYS_doVBlankProcess();
        buttons = JOY_readJoypad(JOY_1);
        pressed = (buttons & ~held & (BUTTON_START | BUTTON_A | BUTTON_B | BUTTON_C)) != 0;
        if (title_step()) leave = pressed;
        else if (pressed) title_skip();
        held = buttons;
    }
    menu_sound_choose();
    screen_close(TRUE);
}

void game_over_open(Menu *m, bool can_continue)
{
    *m = (Menu){{can_continue ? "CONTINUAR DO ÚLTIMO SAVE" : "RECOMEÇAR DO INÍCIO", "VOLTAR AO TÍTULO"}, 2, 0, GAME_OVER_ROW};
    menu_open("FIM DE JOGO");
    menu_draw(m);
    menu_show();
}

bool game_over_screen(bool can_continue)
{
    Menu menu;
    u16 held = 0xFFFF;
    int choice = -1;
    game_over_open(&menu, can_continue);
    while (choice < 0) {
        u16 buttons;
        SYS_doVBlankProcess();
        buttons = JOY_readJoypad(JOY_1);
        choice = menu_step(&menu, buttons & ~held);
        held = buttons;
    }
    screen_close(FALSE);
    return choice == 0;
}
