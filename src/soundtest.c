#include "soundtest.h"
#include "title.h"
#include "resources.h"

#define TITLE_ROW 3
#define LIST_ROW 9 /* Each list takes a heading, the name of the sound and two blank rows. */
#define LIST_ROWS 5
#define HELP_ROW 21
#define COLUMNS 32
#define FADE_FRAMES 10
#define START_FRAMES 30 /* The driver takes a moment to report a new sample as playing. */

typedef struct { const char *name; const u8 *body; u32 size; const u8 *opening; u32 opening_size; bool loops; } Music;
typedef struct { const char *name; const u8 *data; u32 size; } Effect;

static const Music musics[SOUND_TEST_MUSICS] = {
    {"TITULO", music_title_loop, sizeof(music_title_loop), NULL, 0, TRUE},
    {"CRATERIA", music_crateria_arrival_loop, sizeof(music_crateria_arrival_loop),
     music_crateria_arrival_intro, sizeof(music_crateria_arrival_intro), TRUE},
    {"ITEM ENCONTRADO", item_fanfare, sizeof(item_fanfare), NULL, 0, FALSE},
    {"FIM DE JOGO", death_music, sizeof(death_music), NULL, 0, FALSE}
};
static const Effect effects[] = {
    {"TIRO", beam_sfx, sizeof(beam_sfx)},
    {"TIRO DE GELO", ice_sfx, sizeof(ice_sfx)},
    {"TIRO DE ONDA", wave_sfx, sizeof(wave_sfx)},
    {"TIRO CARREGADO", charged_sfx, sizeof(charged_sfx)},
    {"GELO CARREGADO", ice_charged_sfx, sizeof(ice_charged_sfx)},
    {"CARGA", charge_sfx, sizeof(charge_sfx)},
    {"MISSIL", missile_sfx, sizeof(missile_sfx)},
    {"SUPERMISSIL", super_sfx, sizeof(super_sfx)},
    {"TROCA DE ARMA", select_sfx, sizeof(select_sfx)},
    {"GIRO", spin_sfx, sizeof(spin_sfx)},
    {"GIRO DE ATAQUE", screw_sfx, sizeof(screw_sfx)},
    {"GIRO NA AGUA", spin_water_sfx, sizeof(spin_water_sfx)},
    {"POUSO", land_sfx, sizeof(land_sfx)},
    {"PORTA", door_sfx, sizeof(door_sfx)},
    {"DANO", hurt_sfx, sizeof(hurt_sfx)},
    {"INIMIGO ATINGIDO", enemy_hurt_sfx, sizeof(enemy_hurt_sfx)},
    {"INIMIGO DERROTADO", enemy_death_sfx, sizeof(enemy_death_sfx)},
    {"MERGULHO DO INIMIGO", skree_dive_sfx, sizeof(skree_dive_sfx)},
    {"INIMIGO CAVANDO", skree_burrow_sfx, sizeof(skree_burrow_sfx)},
    {"ELEVADOR", elevator_sfx, sizeof(elevator_sfx)},
    {"JOGO SALVO", save_sfx, sizeof(save_sfx)},
    {"MORDIDA", maw_bite_sfx, sizeof(maw_bite_sfx)},
    {"INIMIGO EMERGINDO", alcoon_rise_sfx, sizeof(alcoon_rise_sfx)},
    {"CUSPE DE FOGO", alcoon_spit_sfx, sizeof(alcoon_spit_sfx)},
    {"ATAQUE AEREO", rio_swoop_sfx, sizeof(rio_swoop_sfx)},
    {"CUSPE ACIDO", kihunter_spit_sfx, sizeof(kihunter_spit_sfx)},
    {"GRITO DO TORIZO", torizo_cry_sfx, sizeof(torizo_cry_sfx)},
    {"PASSO DO TORIZO", torizo_step_sfx, sizeof(torizo_step_sfx)},
    {"ONDA DO TORIZO", torizo_wave_sfx, sizeof(torizo_wave_sfx)},
    {"ENTRADA NA AGUA", water_enter_sfx, sizeof(water_enter_sfx)},
    {"SAIDA DA AGUA", water_leave_sfx, sizeof(water_leave_sfx)},
    {"BOLHA 1", bubble_1_sfx, sizeof(bubble_1_sfx)},
    {"BOLHA 2", bubble_2_sfx, sizeof(bubble_2_sfx)},
    {"ENERGIA BAIXA", low_energy_sfx, sizeof(low_energy_sfx)},
    {"SOLTAR BOMBA", bomb_lay_sfx, sizeof(bomb_lay_sfx)},
    {"EXPLOSAO", bomb_sfx, sizeof(bomb_sfx)},
    {"BLOCO QUEBRADO", block_sfx, sizeof(block_sfx)},
    {"ENERGIA", energy_sfx, sizeof(energy_sfx)},
    {"MUNICAO", ammo_sfx, sizeof(ammo_sfx)},
    {"CONFIRMACAO", item_sfx, sizeof(item_sfx)},
    {"MAPA", map_sfx, sizeof(map_sfx)},
    {"LIGA E DESLIGA", toggle_sfx, sizeof(toggle_sfx)},
};
const u16 sound_test_effects = sizeof(effects) / sizeof(effects[0]);

/* "< 03 NAME >", with the row blanked first. */
static void draw_choice(const SoundTest *t, u16 row)
{
    char text[COLUMNS + 1];
    const char *name = row ? effects[t->choice[1]].name : musics[t->choice[0]].name;
    u16 line = LIST_ROW + row * LIST_ROWS + 2, palette = t->row == row ? PAL3 : PAL2;
    sprintf(text, "< %02u %s >", t->choice[row] + 1, name);
    SYS_disableInts();
    VDP_clearTextLine(line);
    screen_text(row ? "EFEITOS" : "MUSICAS", line - 2, palette);
    screen_text(text, line, palette);
    SYS_enableInts();
}

static void play_music(SoundTest *t)
{
    const Music *music = &musics[t->choice[0]];
    if (music->opening) XGM2_playPCMEx(music->opening, music->opening_size, SOUND_PCM_CH1, 15, TRUE, FALSE);
    else XGM2_playPCMEx(music->body, music->size, SOUND_PCM_CH1, 15, TRUE, music->loops);
    t->wait = music->opening ? START_FRAMES : 0;
}

static void stop(SoundTest *t)
{
    XGM2_stopPCM(SOUND_PCM_CH1);
    XGM2_stopPCM(SOUND_PCM_CH2);
    t->wait = 0;
}

void sound_test_open(SoundTest *t)
{
    u16 colors[64];
    *t = (SoundTest){0};
    screen_open();
    memset(colors, 0, sizeof colors);
    colors[32 + 3] = RGB24_TO_VDPCOLOR(0xFCFCFC);
    colors[48 + 3] = RGB24_TO_VDPCOLOR(0xFCD824);
    SYS_disableInts();
    screen_text("TESTE DE SOM", TITLE_ROW, PAL2);
    screen_text("CIMA E BAIXO: LISTA", HELP_ROW, PAL2);
    screen_text("ESQUERDA E DIREITA: ESCOLHER", HELP_ROW + 1, PAL2);
    screen_text("A OU C: TOCAR   B: PARAR", HELP_ROW + 2, PAL2);
    screen_text("START: VOLTAR", HELP_ROW + 3, PAL2);
    SYS_enableInts();
    draw_choice(t, 0);
    draw_choice(t, 1);
    PAL_fadeInAll(colors, FADE_FRAMES, FALSE);
}

bool sound_test_step(SoundTest *t, u16 pressed)
{
    u16 count = t->row ? sound_test_effects : SOUND_TEST_MUSICS, *choice = &t->choice[t->row];
    if (pressed & BUTTON_START) { stop(t); return TRUE; }
    if (pressed & (BUTTON_UP | BUTTON_DOWN)) {
        t->row = !t->row;
        draw_choice(t, 0);
        draw_choice(t, 1);
    } else if (pressed & (BUTTON_LEFT | BUTTON_RIGHT)) {
        if (pressed & BUTTON_LEFT) *choice = *choice ? *choice - 1 : count - 1;
        else *choice = *choice + 1 < count ? *choice + 1 : 0;
        draw_choice(t, t->row);
    } else if (pressed & BUTTON_B) stop(t);
    else if (pressed & (BUTTON_A | BUTTON_C)) {
        if (t->row) XGM2_playPCMEx(effects[*choice].data, effects[*choice].size, SOUND_PCM_CH2, 15, FALSE, FALSE);
        else play_music(t);
    } else if (t->wait > 1) --t->wait;
    else if (t->wait && !XGM2_isPlayingPCM(SOUND_PCM_CH1_MSK)) { /* The opening is over: its music is the only one with one. */
        XGM2_playPCMEx(music_crateria_arrival_loop, sizeof(music_crateria_arrival_loop), SOUND_PCM_CH1, 15, TRUE, TRUE);
        t->wait = 0;
    }
    return FALSE;
}

void sound_test_screen(void)
{
    SoundTest test;
    u16 held = 0xFFFF, buttons;
    bool leave = FALSE;
    sound_test_open(&test);
    while (!leave) {
        SYS_doVBlankProcess();
        buttons = JOY_readJoypad(JOY_1);
        leave = sound_test_step(&test, buttons & ~held);
        held = buttons;
    }
    screen_close();
}
