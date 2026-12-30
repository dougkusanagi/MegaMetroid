#pragma once
#include <genesis.h>

/* A screen of the title to listen to the music and the effects of the game. */
extern const u16 sound_test_effects; /* How many there are. */

typedef struct {
    u16 row, choice[2]; /* The list in use, music or effects, and the place in each. */
    u16 playing; /* The last music asked for. */
    u16 wait; /* Frames before the driver is asked whether the opening of the music is over; 0 when nothing follows it. */
} SoundTest;

void sound_test_open(SoundTest *test);
/* One frame, given the buttons just pressed. Returns TRUE to leave. */
bool sound_test_step(SoundTest *test, u16 pressed);
/* The whole screen, until the player leaves. */
void sound_test_screen(void);
