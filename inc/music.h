#pragma once
#include <genesis.h>

/* The music of the game. A track that starts with an opening goes on to its body, which repeats; the driver does not
   chain them, so whoever plays one asks for the body when the opening is over. A song, in the place of both, is played
   by the sound chip and not from a recording: it goes round by itself. */
enum { MUSIC_TITLE, MUSIC_CRATERIA, MUSIC_BRINSTAR, MUSIC_CAVE, MUSIC_BOSS, MUSIC_ITEM, MUSIC_DEATH, MUSIC_COUNT };

typedef struct { const char *name; const u8 *opening; u32 opening_size; const u8 *body; u32 size; bool loops; const u8 *song; } Music;
extern const Music musics[MUSIC_COUNT];

void music_play(u16 track); /* From the start. */
void music_body(u16 track);
void music_stop(void);
bool music_playing(void);
