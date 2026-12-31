#include "filescreen.h"
#include "menu.h"
#include "resources.h"

#define GAME_ROW 5
#define GAME_ROWS 5
#define BELOW_ROW 20 /* Four rows of choices, or a question. */
#define BELOW_ROWS 8
#define HELMET_X 88
#define DATA_COLUMN 15
#define TIME_COLUMN 26
#define TANKS_IN_A_ROW 7
/* The game chosen, as the original does it: the helmet turns in two steps and then its visor shines. */
#define TURN_TICKS 4
#define FRONT_TICKS 12
#define SHINE_TICKS 20
#define SHINE_STEP 8
#define CHOSEN_TICKS (SHINE_TICKS + MENU_SHINES * SHINE_STEP)

/* The rows below the games, after them in selected. */
enum { ROW_COPY = SAVE_SLOTS, ROW_ERASE, ROW_SOUND, ROW_BACK, ROW_COUNT };
#define ROW_NO ROW_SOUND /* In a question. */
#define ROW_YES ROW_BACK

static const char *const names[SAVE_SLOTS] = {"SAMUS A", "SAMUS B", "SAMUS C"};

static s16 helmet_y(u16 i) { return (GAME_ROW + i * GAME_ROWS) * 8 - 5; }

static bool any_used(const FileScreen *s)
{
    u16 i;
    for (i = 0; i < SAVE_SLOTS; ++i) if (s->games[i].used) return TRUE;
    return FALSE;
}

static void read_games(FileScreen *s)
{
    u16 i, kept = savefile_selected();
    for (i = 0; i < SAVE_SLOTS; ++i) {
        savefile_select(i);
        s->games[i].used = savefile_read(s->save);
        if (!s->games[i].used) continue;
        s->games[i].energy = s->save->energy % 100;
        s->games[i].full_tanks = s->save->energy / 100;
        s->games[i].tanks = s->save->energy_max / 100;
        s->games[i].seconds = s->save->seconds;
    }
    savefile_select(kept);
}

static void draw_games(const FileScreen *s)
{
    u16 i, k;
    char text[12];
    menu_clear(GAME_ROW - 1, GAME_ROWS * SAVE_SLOTS);
    for (i = 0; i < SAVE_SLOTS; ++i) {
        u16 row = GAME_ROW + i * GAME_ROWS;
        u32 minutes = s->games[i].seconds / 60;
        menu_text_big(names[i], 3, row, PAL0);
        menu_helmet(i, HELMET_X, helmet_y(i), 0);
        if (!s->games[i].used) continue;
        menu_text("TEMPO", TIME_COLUMN, row, PAL0);
        sprintf(text, "ENERGIA %02u", s->games[i].energy);
        menu_text(text, DATA_COLUMN, row, PAL0);
        for (k = 0; k < s->games[i].tanks; ++k)
            menu_tile(k < s->games[i].full_tanks ? MENU_TANK_FULL : MENU_TANK_EMPTY, DATA_COLUMN + k % TANKS_IN_A_ROW, row + 1 + k / TANKS_IN_A_ROW);
        if (minutes > 99 * 60 + 59) minutes = 99 * 60 + 59;
        sprintf(text, "%02u:%02u", (u16)minutes / 60, (u16)minutes % 60);
        menu_text(text, TIME_COLUMN, row + 1, PAL0);
    }
}

static void draw_question(const FileScreen *s)
{
    char text[40];
    if (s->mode == FILE_COPY_SURE) {
        sprintf(text, "COPIAR %s PARA %s?", names[s->from], names[s->to]);
        menu_text_centred(text, BELOW_ROW, PAL0);
        if (s->games[s->to].used) {
            sprintf(text, "%s SERÁ SUBSTITUÍDO.", names[s->to]);
            menu_text_centred(text, BELOW_ROW + 2, PAL0);
        }
    } else {
        sprintf(text, "APAGAR %s?", names[s->from]);
        menu_text_centred(text, BELOW_ROW, PAL0);
        menu_text_centred("NÃO DÁ PARA DESFAZER.", BELOW_ROW + 2, PAL0);
    }
    menu_text("NÃO", 4, BELOW_ROW + 4, PAL0);
    menu_text("SIM", 4, BELOW_ROW + 6, PAL0);
}

static void draw_below(const FileScreen *s)
{
    menu_clear(BELOW_ROW - 1, BELOW_ROWS + 1);
    switch (s->mode) {
    case FILE_PICK:
        if (any_used(s)) {
            menu_text("COPIAR JOGO", 4, BELOW_ROW, PAL0);
            menu_text("APAGAR JOGO", 4, BELOW_ROW + 2, PAL0);
        } else if (s->failed) menu_text_centred("NÃO FOI POSSÍVEL GRAVAR.", BELOW_ROW + 1, PAL0);
        menu_text("TESTE DE SOM", 4, BELOW_ROW + 4, PAL0);
        menu_text("TÍTULO", 4, BELOW_ROW + 6, PAL0);
        if (s->failed && any_used(s)) menu_text_centred("NÃO FOI POSSÍVEL GRAVAR.", BELOW_ROW + 7, PAL0);
        break;
    case FILE_COPY_FROM: menu_text_centred("COPIAR QUAL JOGO?", BELOW_ROW, PAL0); break;
    case FILE_COPY_TO: menu_text_centred("COPIAR PARA ONDE?", BELOW_ROW, PAL0); break;
    case FILE_ERASE: menu_text_centred("APAGAR QUAL JOGO?", BELOW_ROW, PAL0); break;
    default: draw_question(s); return;
    }
    if (s->mode != FILE_PICK) menu_text("CANCELAR", 4, BELOW_ROW + 6, PAL0);
}

static bool can_choose(const FileScreen *s, u16 row)
{
    switch (s->mode) {
    case FILE_PICK: return (row != ROW_COPY && row != ROW_ERASE) || any_used(s);
    case FILE_COPY_FROM: case FILE_ERASE: return row == ROW_BACK || (row < SAVE_SLOTS && s->games[row].used);
    case FILE_COPY_TO: return row == ROW_BACK || (row < SAVE_SLOTS && row != s->from);
    default: return row == ROW_NO || row == ROW_YES;
    }
}

static void point(const FileScreen *s)
{
    if (s->selected < SAVE_SLOTS) menu_cursor(6, (GAME_ROW + s->selected * GAME_ROWS) * 8 + 4);
    else menu_cursor(14, (BELOW_ROW + (s->selected - SAVE_SLOTS) * 2) * 8);
}

static void set_mode(FileScreen *s, u16 mode, u16 selected)
{
    u16 i;
    s->mode = mode;
    s->selected = selected;
    while (!can_choose(s, s->selected)) s->selected = s->selected + 1 < ROW_COUNT ? s->selected + 1 : 0;
    for (i = 0; i < SAVE_SLOTS; ++i)
        if (!s->games[i].used)
            menu_text_big(mode == FILE_PICK ? "NOVO JOGO" : "LIVRE    ", DATA_COLUMN, GAME_ROW + i * GAME_ROWS, PAL0);
    draw_below(s);
    point(s);
}

void file_open(FileScreen *s, MmSave *save)
{
    memset(s, 0, sizeof *s);
    s->save = save;
    menu_open("DADOS DA SAMUS");
    read_games(s);
    draw_games(s);
    set_mode(s, FILE_PICK, savefile_selected());
    if (!XGM2_isPlayingPCM(SOUND_PCM_CH1_MSK)) XGM2_playPCMEx(music_title_loop, sizeof(music_title_loop), SOUND_PCM_CH1, 15, TRUE, TRUE);
    menu_show();
}

static void finish_question(FileScreen *s, bool sure)
{
    u16 kept = savefile_selected(), row = s->mode == FILE_COPY_SURE ? ROW_COPY : ROW_ERASE;
    if (sure) {
        savefile_select(s->from);
        if (s->mode == FILE_COPY_SURE) {
            s->failed = !savefile_read(s->save);
            savefile_select(s->to);
            if (!s->failed) s->failed = !savefile_write(s->save);
        } else s->failed = !savefile_erase();
        savefile_select(kept);
        read_games(s);
        draw_games(s);
    }
    set_mode(s, FILE_PICK, row);
}

static FileChoice confirm(FileScreen *s)
{
    u16 row = s->selected;
    switch (s->mode) {
    case FILE_PICK:
        s->failed = FALSE;
        if (row == ROW_SOUND) return FILE_SOUND_TEST;
        if (row == ROW_BACK) return FILE_BACK;
        if (row == ROW_COPY) set_mode(s, FILE_COPY_FROM, 0);
        else if (row == ROW_ERASE) set_mode(s, FILE_ERASE, 0);
        else { savefile_select(row); s->mode = FILE_CHOSEN; s->ticks = 0; }
        break;
    case FILE_COPY_FROM:
        if (row == ROW_BACK) { set_mode(s, FILE_PICK, ROW_COPY); break; }
        s->from = row;
        set_mode(s, FILE_COPY_TO, 0);
        break;
    case FILE_COPY_TO:
        if (row == ROW_BACK) { set_mode(s, FILE_PICK, ROW_COPY); break; }
        s->to = row;
        set_mode(s, FILE_COPY_SURE, ROW_NO);
        break;
    case FILE_ERASE:
        if (row == ROW_BACK) { set_mode(s, FILE_PICK, ROW_ERASE); break; }
        s->from = row;
        set_mode(s, FILE_ERASE_SURE, ROW_NO);
        break;
    default: finish_question(s, row == ROW_YES);
    }
    return FILE_NONE;
}

FileChoice file_step(FileScreen *s, u16 pressed)
{
    FileChoice choice = FILE_NONE;
    if (s->mode == FILE_CHOSEN) {
        u16 i = s->selected;
        ++s->ticks;
        menu_helmet(i, HELMET_X, helmet_y(i), s->ticks < TURN_TICKS ? 0 : s->ticks < FRONT_TICKS ? 1 : 2);
        if (s->ticks >= SHINE_TICKS) menu_shine(HELMET_X + 4, helmet_y(i) + 10, (s->ticks - SHINE_TICKS) / SHINE_STEP);
        menu_animate();
        return s->ticks >= CHOSEN_TICKS ? FILE_PLAY : FILE_NONE;
    }
    /* Cancel wins when both buttons arrive in the same frame. */
    if (pressed & BUTTON_B) {
        menu_sound_move();
        if (s->mode == FILE_PICK) choice = FILE_BACK;
        else set_mode(s, FILE_PICK, s->mode == FILE_ERASE || s->mode == FILE_ERASE_SURE ? ROW_ERASE : ROW_COPY);
    } else if (pressed & (BUTTON_START | BUTTON_A | BUTTON_C)) {
        menu_sound_choose();
        choice = confirm(s);
    } else if (pressed & (BUTTON_UP | BUTTON_DOWN)) {
        u16 row = s->selected;
        do {
            if (pressed & BUTTON_UP) row = row ? row - 1 : ROW_COUNT - 1;
            else row = row + 1 < ROW_COUNT ? row + 1 : 0;
        } while (!can_choose(s, row));
        if (row != s->selected) menu_sound_move();
        s->selected = row;
        point(s);
    }
    menu_animate();
    return choice;
}

FileChoice file_screen(MmSave *save)
{
    static FileScreen screen;
    u16 held = 0xFFFF; /* What is already down when the screen opens does not count. */
    FileChoice choice = FILE_NONE;
    file_open(&screen, save);
    while (choice == FILE_NONE) {
        u16 buttons;
        SYS_doVBlankProcess();
        buttons = JOY_readJoypad(JOY_1);
        choice = file_step(&screen, buttons & ~held);
        held = buttons;
    }
    screen_close(choice == FILE_BACK);
    return choice;
}
