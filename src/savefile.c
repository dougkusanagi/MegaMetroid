#include "savefile.h"

static u8 bytes[MM_SAVE_BYTES];

static void read_copy(u16 copy)
{
    u16 i;
    SRAM_enableRO();
    for (i = 0; i < MM_SAVE_BYTES; ++i) bytes[i] = SRAM_readByte(copy * SAVE_COPY_SPACING + i);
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
    static MmSave last;
    unsigned sequence = 0;
    int newest = read_newest(&last, &sequence), copy = newest == 0 ? 1 : 0;
    u16 i;
    bool kept = TRUE;
    mm_save_pack(save, (sequence + 1) & 0xFFFF, bytes);
    SRAM_enable();
    for (i = 0; i < MM_SAVE_BYTES; ++i) SRAM_writeByte(copy * SAVE_COPY_SPACING + i, bytes[i]);
    for (i = 0; i < MM_SAVE_BYTES; ++i) if (SRAM_readByte(copy * SAVE_COPY_SPACING + i) != bytes[i]) kept = FALSE;
    SRAM_disable();
    return kept;
}
