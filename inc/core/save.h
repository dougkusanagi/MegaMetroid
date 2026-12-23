#ifndef MM_SAVE_H
#define MM_SAVE_H
/* Portable C: the saved game (7.4) and its bytes, the same on any machine. See docs/adr/0003. */
#include "item.h"
#include "worldmap.h"

/* Places Samus can save at. A number is never reused: it says where the game continues. */
enum { MM_STATION_SHIP, MM_STATION_COUNT };

typedef struct {
    MmProgress progress;
    int energy_max, missiles_max, supers_max; /* Saving refills, so the capacities are all there is to keep. */
    int station; /* MM_STATION_* */
    unsigned char explored[MM_MAP_BYTES];
} MmSave;

/* Every bytes argument holds MM_SAVE_BYTES.
   Two copies are kept and the older one is written, so losing power half way leaves the other intact. */
#define MM_SAVE_COPIES 2
#define MM_SAVE_VERSION 1
#define MM_SAVE_BYTES (22 + MM_MAP_BYTES)

void mm_save_pack(const MmSave *save, unsigned sequence, unsigned char *bytes);
/* Returns 0, leaving save alone, when the bytes are not a whole save of this version. */
int mm_save_unpack(const unsigned char *bytes, MmSave *save, unsigned *sequence);
/* Copy written last, from which copies are valid and their sequence numbers; -1 if there is none. */
int mm_save_newest(const int *valid, const unsigned *sequence);
#endif
