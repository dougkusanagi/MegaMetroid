#pragma once
#include "savefile.h"

/* The three games: continue one, start one in an empty place, copy and erase. */
typedef enum { FILE_NONE, FILE_PLAY, FILE_SOUND_TEST, FILE_BACK } FileChoice; /* FILE_PLAY: savefile_selected() is the game. */

typedef enum { FILE_PICK, FILE_COPY_FROM, FILE_COPY_TO, FILE_COPY_SURE, FILE_ERASE, FILE_ERASE_SURE, FILE_CHOSEN } FileMode;

typedef struct {
    struct { bool used; u16 energy, tanks, full_tanks; u32 seconds; } games[SAVE_SLOTS];
    u16 mode, selected, from, to, ticks; /* selected: the games, then the rows below them. */
    bool failed; /* The last copy or erasure was not kept. */
    MmSave *save; /* Room to read a game. */
} FileScreen;

void file_open(FileScreen *screen, MmSave *save);
FileChoice file_step(FileScreen *screen, u16 pressed);
/* The whole screen, until the player chooses. */
FileChoice file_screen(MmSave *save);
