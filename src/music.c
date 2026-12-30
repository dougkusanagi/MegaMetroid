#include "music.h"
#include "resources.h"
#include "far_music.h"

const Music musics[MUSIC_COUNT] = {
    [MUSIC_TITLE] = {"TÍTULO", NULL, 0, music_title_loop, sizeof(music_title_loop), TRUE},
    [MUSIC_CRATERIA] = {"CRATERIA", music_crateria_arrival_intro, sizeof(music_crateria_arrival_intro),
                        music_crateria_arrival_loop, sizeof(music_crateria_arrival_loop), TRUE},
    [MUSIC_BRINSTAR] = {"BRINSTAR", music_brinstar_intro, sizeof(music_brinstar_intro),
                        music_brinstar_loop, sizeof(music_brinstar_loop), TRUE},
    [MUSIC_CAVE] = {"CAVERNA", NULL, 0, music_cave_loop, sizeof(music_cave_loop), TRUE},
    [MUSIC_BOSS] = {"CHEFE", music_boss_intro, sizeof(music_boss_intro), music_boss_loop, sizeof(music_boss_loop), TRUE},
    [MUSIC_ITEM] = {"ITEM ENCONTRADO", NULL, 0, item_fanfare, sizeof(item_fanfare), FALSE},
    [MUSIC_DEATH] = {"FIM DE JOGO", NULL, 0, death_music, sizeof(death_music), FALSE}
};

void music_body(u16 track)
{
    XGM2_playPCMEx(musics[track].body, musics[track].size, SOUND_PCM_CH1, 15, TRUE, musics[track].loops); /* Half rate, like every track. */
}

void music_play(u16 track)
{
    if (musics[track].opening) XGM2_playPCMEx(musics[track].opening, musics[track].opening_size, SOUND_PCM_CH1, 15, TRUE, FALSE);
    else music_body(track);
}
