#include "savefile.h"

static u8 bytes[MM_SAVE_BYTES];
static u16 selected;
static MmSave scratch; /* Of the writes, which only want to know which copy is the newest. */

void savefile_select(u16 slot) { selected = slot; }
u16 savefile_selected(void) { return selected; }

/* The battery memory takes the place of the ROM from $200000 up, where the graphics are: nothing may read them
   meanwhile, not even the DMA of an interrupt. Few bytes at a time, so that the interrupts wait only a few lines.
   The sounds are below it (src/boot/md.ld), but for the music of res/far_music.res, which no place to save has. */
#define SPAN 32
static void sram_open(void) { SYS_disableInts(); SRAM_enable(); }
static void sram_close(void) { SRAM_disable(); SYS_enableInts(); }

static void read_bytes(u16 at, u8 *to, u16 count)
{
    u16 i, part;
    for (i = 0; i < count;) {
        sram_open();
        for (part = 0; part < SPAN && i < count; ++part, ++i) to[i] = SRAM_readByte(at + i);
        sram_close();
    }
}

static bool write_bytes(u16 at, const u8 *from, u16 count)
{
    u16 i, part;
    bool kept = TRUE;
    for (i = 0; i < count;) {
        sram_open();
        for (part = 0; part < SPAN && i < count; ++part, ++i) {
            SRAM_writeByte(at + i, from[i]);
            if (SRAM_readByte(at + i) != from[i]) kept = FALSE;
        }
        sram_close();
    }
    return kept;
}

static u16 copy_at(u16 copy) { return selected * SAVE_SLOT_SPACING + copy * SAVE_COPY_SPACING; }

/* Leaves in save the newest copy and returns its number, or -1. */
static int read_newest(MmSave *save, unsigned *sequence)
{
    static MmSave other;
    int valid[MM_SAVE_COPIES], newest;
    unsigned sequences[MM_SAVE_COPIES] = {0, 0};
    read_bytes(copy_at(0), bytes, MM_SAVE_BYTES);
    valid[0] = mm_save_unpack(bytes, save, &sequences[0]);
    read_bytes(copy_at(1), bytes, MM_SAVE_BYTES);
    valid[1] = mm_save_unpack(bytes, &other, &sequences[1]);
    newest = mm_save_newest(valid, sequences);
    if (newest == 1) *save = other;
    if (newest >= 0) *sequence = sequences[newest];
    return newest;
}

bool savefile_read(MmSave *save)
{
    unsigned sequence;
    return read_newest(save, &sequence) >= 0;
}

bool savefile_write(const MmSave *save)
{
    unsigned sequence = 0;
    int newest = read_newest(&scratch, &sequence), copy = newest == 0 ? 1 : 0;
    mm_save_pack(save, (sequence + 1) & 0xFFFF, bytes);
    return write_bytes(copy_at(copy), bytes, MM_SAVE_BYTES);
}

/* The older copy goes first: losing power half way leaves the game as it was, not an older one. */
bool savefile_erase(void)
{
    unsigned sequence = 0;
    int newest = read_newest(&scratch, &sequence);
    u16 older = copy_at(newest == 0 ? 1 : 0), newer = copy_at(newest == 0 ? 0 : 1);
    static const u8 none = 0;
    bool gone = write_bytes(older, &none, 1);
    return write_bytes(newer, &none, 1) && gone;
}
