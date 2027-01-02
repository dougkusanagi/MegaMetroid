#include "music.h"
#include "resources.h"
#include "far_music.h"

const Music musics[MUSIC_COUNT] = {
    [MUSIC_TITLE] = {"TÍTULO", NULL, 0, music_title_loop, sizeof(music_title_loop), TRUE},
    [MUSIC_CRATERIA] = {"CRATERIA", music_crateria_arrival_intro, sizeof(music_crateria_arrival_intro),
                        music_crateria_arrival_loop, sizeof(music_crateria_arrival_loop), TRUE},
    [MUSIC_BRINSTAR] = {"BRINSTAR", .loops = TRUE, .song = music_brinstar},
    [MUSIC_CAVE] = {"CAVERNA", NULL, 0, music_cave_loop, sizeof(music_cave_loop), TRUE},
    [MUSIC_BOSS] = {"CHEFE", music_boss_intro, sizeof(music_boss_intro), music_boss_loop, sizeof(music_boss_loop), TRUE},
    [MUSIC_ITEM] = {"ITEM ENCONTRADO", NULL, 0, item_fanfare, sizeof(item_fanfare), FALSE},
    [MUSIC_DEATH] = {"FIM DE JOGO", NULL, 0, death_music, sizeof(death_music), FALSE}
};

static bool song_on; /* The driver takes its time to stop a song: asked only if there is one. */

static void stop_song(void)
{
    if (song_on) XGM2_stop();
    song_on = FALSE;
}

void music_stop(void)
{
    XGM2_stopPCM(SOUND_PCM_CH1);
    stop_song();
}

bool music_playing(void) { return song_on ? XGM2_isPlaying() : XGM2_isPlayingPCM(SOUND_PCM_CH1_MSK) != 0; }

void music_body(u16 track)
{
    if (musics[track].song) {
        XGM2_stopPCM(SOUND_PCM_CH1);
        XGM2_play(musics[track].song);
        song_on = TRUE;
        return;
    }
    stop_song();
    XGM2_playPCMEx(musics[track].body, musics[track].size, SOUND_PCM_CH1, 15, TRUE, musics[track].loops); /* Half rate, like every track. */
}

void music_play(u16 track)
{
    if (!musics[track].opening) { music_body(track); return; }
    stop_song();
    XGM2_playPCMEx(musics[track].opening, musics[track].opening_size, SOUND_PCM_CH1, 15, TRUE, FALSE);
}
