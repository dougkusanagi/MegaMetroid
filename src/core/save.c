#include "core/save.h"

/* 0 "MMSV", 4 version, 5 station, 6 sequence, 8 collected, 12 abilities, 14 energy, 16 missiles,
   18 supers, 20 explored cells of Crateria, then the abilities turned off (from version 2 on), energy, missiles,
   supers and the explored cells of Brinstar (from version 3 on), the seconds played (from version 4 on), the doors opened (from version 5 on) and the checksum. Numbers have the high byte first. */
static void put(unsigned char *at, unsigned long value, int size)
{
    while (size--) { at[size] = (unsigned char)(value & 0xFF); value >>= 8; }
}

static unsigned long get(const unsigned char *at, int size)
{
    unsigned long value = 0;
    while (size--) value = value << 8 | *at++;
    return value;
}

/* The second sum depends on the order; starting off zero refuses an empty memory. */
static unsigned checksum(const unsigned char *bytes, int size)
{
    unsigned char a = 0x5A, b = 0xA5;
    int i;
    for (i = 0; i < size; ++i) {
        a = (unsigned char)(a + bytes[i]);
        b = (unsigned char)(b + a);
    }
    return (unsigned)a << 8 | b;
}

void mm_save_pack(const MmSave *s, unsigned sequence, unsigned char *out)
{
    int i;
    out[0] = 'M'; out[1] = 'M'; out[2] = 'S'; out[3] = 'V';
    out[4] = MM_SAVE_VERSION;
    out[5] = (unsigned char)s->station;
    put(out + 6, sequence, 2);
    put(out + 8, s->progress.collected, 4);
    put(out + 12, s->progress.abilities, 2);
    put(out + 14, (unsigned long)s->energy_max, 2);
    put(out + 16, (unsigned long)s->missiles_max, 2);
    put(out + 18, (unsigned long)s->supers_max, 2);
    for (i = 0; i < MM_MAP_BYTES; ++i) out[20 + i] = s->explored[MM_MAP_CRATERIA][i];
    out += 20 + MM_MAP_BYTES;
    put(out, s->progress.unequipped, 2);
    put(out + 2, (unsigned long)s->energy, 2);
    put(out + 4, (unsigned long)s->missiles, 2);
    put(out + 6, (unsigned long)s->supers, 2);
    for (i = 0; i < MM_SAVE_BRINSTAR_BYTES; ++i) out[8 + i] = s->explored[MM_MAP_BRINSTAR][i];
    put(out + 8 + MM_SAVE_BRINSTAR_BYTES, s->seconds, 4);
    put(out + 12 + MM_SAVE_BRINSTAR_BYTES, s->progress.doors, 2);
    out -= 20 + MM_MAP_BYTES;
    put(out + MM_SAVE_BYTES - 2, checksum(out, MM_SAVE_BYTES - 2), 2);
}

int mm_save_unpack(const unsigned char *in, MmSave *s, unsigned *sequence)
{
    int i, size = in[4] == 1 ? 20 + MM_MAP_BYTES : in[4] == 2 ? 22 + MM_MAP_BYTES :
        in[4] == 3 ? MM_SAVE_BYTES - 8 : in[4] == 4 ? MM_SAVE_BYTES - 4 : MM_SAVE_BYTES - 2; /* Up to the checksum. */
    if (in[0] != 'M' || in[1] != 'M' || in[2] != 'S' || in[3] != 'V' || !in[4] || in[4] > MM_SAVE_VERSION ||
        in[5] >= MM_STATION_COUNT || get(in + size, 2) != checksum(in, size)) return 0;
    s->station = in[5];
    *sequence = (unsigned)get(in + 6, 2);
    s->progress.collected = get(in + 8, 4);
    s->progress.abilities = (unsigned short)get(in + 12, 2);
    s->progress.unequipped = in[4] == 1 ? 0 : (unsigned short)get(in + 20 + MM_MAP_BYTES, 2);
    s->energy_max = (int)get(in + 14, 2);
    s->missiles_max = (int)get(in + 16, 2);
    s->supers_max = (int)get(in + 18, 2);
    s->energy = s->energy_max; s->missiles = s->missiles_max; s->supers = s->supers_max;
    for (i = 0; i < MM_MAP_BYTES; ++i) { s->explored[MM_MAP_CRATERIA][i] = in[20 + i]; s->explored[MM_MAP_BRINSTAR][i] = 0; }
    s->seconds = in[4] < 4 ? 0 : get(in + 28 + MM_MAP_BYTES + MM_SAVE_BRINSTAR_BYTES, 4);
    s->progress.doors = in[4] < 5 ? 0 : (unsigned short)get(in + 32 + MM_MAP_BYTES + MM_SAVE_BRINSTAR_BYTES, 2);
    if (in[4] < 3) return 1;
    in += 20 + MM_MAP_BYTES;
    s->energy = (int)get(in + 2, 2);
    s->missiles = (int)get(in + 4, 2);
    s->supers = (int)get(in + 6, 2);
    for (i = 0; i < MM_SAVE_BRINSTAR_BYTES; ++i) s->explored[MM_MAP_BRINSTAR][i] = in[8 + i];
    return 1;
}

int mm_save_newest(const int *valid, const unsigned *sequence)
{
    if (!valid[0] || !valid[1]) return valid[0] ? 0 : valid[1] ? 1 : -1;
    /* The number wraps after 65535 saves: the newer one is less than half a turn ahead. */
    return ((sequence[1] - sequence[0]) & 0xFFFF) < 0x8000 ? 1 : 0;
}
