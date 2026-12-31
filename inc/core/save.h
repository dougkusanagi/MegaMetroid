#ifndef MM_SAVE_H
#define MM_SAVE_H
/* Portable C: the saved game (7.4) and its bytes, the same on any machine. See docs/adr/0003. */
#include "item.h"
#include "worldmap.h"

/* Places Samus can save at. A number is never reused: it says where the game continues. */
enum { MM_STATION_SHIP, MM_STATION_CRATERIA, MM_STATION_COUNT };

typedef struct {
    MmProgress progress;
    int energy, missiles, supers; /* What she had: saving does not refill. */
    int energy_max, missiles_max, supers_max;
    int station; /* MM_STATION_* */
    unsigned long seconds; /* Played. */
    unsigned char explored[MM_MAP_AREAS][MM_MAP_BYTES];
} MmSave;

/* Every bytes argument holds MM_SAVE_BYTES.
   Two copies are kept and the older one is written, so losing power half way leaves the other intact. */
#define MM_SAVE_COPIES 2
/* Version 2 added what is turned off (docs/adr/0009); a version 1 save is still read, with everything on.
   Version 3 added energy and ammo, which the older ones give back full, and the map of Brinstar (docs/adr/0012).
   Version 4 added the time played, which starts from zero in the older ones (docs/adr/0014).
   Version 5 added the coloured doors opened, all shut in the older ones (docs/adr/0018). */
#define MM_SAVE_VERSION 5
/* Brinstar takes the first 22 rows of its map: with these, a copy fits in the 512 bytes the older versions gave it. */
#define MM_SAVE_BRINSTAR_BYTES (24 * MM_MAP_COLUMNS / 8)
#define MM_SAVE_BYTES (36 + MM_MAP_BYTES + MM_SAVE_BRINSTAR_BYTES)

void mm_save_pack(const MmSave *save, unsigned sequence, unsigned char *bytes);
/* Returns 0, leaving save alone, when the bytes are not a whole save of a known version. */
int mm_save_unpack(const unsigned char *bytes, MmSave *save, unsigned *sequence);
/* Copy written last, from which copies are valid and their sequence numbers; -1 if there is none. */
int mm_save_newest(const int *valid, const unsigned *sequence);
#endif
