#include "savefile.h"

static u8 bytes[MM_SAVE_BYTES];
static u16 selected;
static MmSave scratch; /* Of the writes, which only want to know which copy is the newest. */

void savefile_select(u16 slot) { selected = slot; }
u16 savefile_selected(void) { return selected; }

static u16 copy_at(u16 copy) { return selected * SAVE_SLOT_SPACING + copy * SAVE_COPY_SPACING; }

static void read_copy(u16 copy)
{
    u16 i, at = copy_at(copy);
    SRAM_enableRO();
    for (i = 0; i < MM_SAVE_BYTES; ++i) bytes[i] = SRAM_readByte(at + i);
    SRAM_disable();
}

/* Leaves in save the newest copy and returns its number, or -1. */
static int read_newest(MmSave *save, unsigned *sequence)
{
    static MmSave other;
    int valid[MM_SAVE_COPIES], newest;
    unsigned sequences[MM_SAVE_COPIES] = {0, 0};
    read_copy(0);
    valid[0] = mm_save_unpack(bytes, save, &sequences[0]);
    read_copy(1);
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
    u16 i, at = copy_at(copy);
    bool kept = TRUE;
    mm_save_pack(save, (sequence + 1) & 0xFFFF, bytes);
    SRAM_enable();
    for (i = 0; i < MM_SAVE_BYTES; ++i) SRAM_writeByte(at + i, bytes[i]);
    for (i = 0; i < MM_SAVE_BYTES; ++i) if (SRAM_readByte(at + i) != bytes[i]) kept = FALSE;
    SRAM_disable();
    return kept;
}

/* The older copy goes first: losing power half way leaves the game as it was, not an older one. */
bool savefile_erase(void)
{
    unsigned sequence = 0;
    int newest = read_newest(&scratch, &sequence);
    u16 older = copy_at(newest == 0 ? 1 : 0), newer = copy_at(newest == 0 ? 0 : 1);
    bool gone;
    SRAM_enable();
    SRAM_writeByte(older, 0);
    SRAM_writeByte(newer, 0);
    gone = !SRAM_readByte(older) && !SRAM_readByte(newer);
    SRAM_disable();
    return gone;
}
