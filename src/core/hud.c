#include "core/hud.h"
#include "core/weapon.h"

/* In 16 bits, or the 68000 calls a software division for each digit. */
static void digits(unsigned char *cell, unsigned short value, short count)
{
    while (count--) {
        unsigned short rest = value / 10;
        cell[count] = (unsigned char)(MM_HUD_DIGIT0 + value - rest * 10);
        value = rest;
    }
}

static void icon(unsigned char cells[MM_HUD_ICON_ROWS][MM_HUD_COLUMNS], int column, int width, int first)
{
    int row, i;
    for (row = 0; row < 2; ++row)
        for (i = 0; i < width; ++i) cells[row + 1][column + i] = (unsigned char)(first + row * width + i);
}

void mm_hud_cells(const MmHudState *s, unsigned char cells[MM_HUD_ICON_ROWS][MM_HUD_COLUMNS])
{
    int row, i;
    unsigned short tanks, full, energy;
    for (row = 0; row < MM_HUD_ICON_ROWS; ++row)
        for (i = 0; i < MM_HUD_COLUMNS; ++i) cells[row][i] = MM_HUD_BLANK;
    for (i = MM_HUD_MAP_COLUMN; i < MM_HUD_COLUMNS - 1; ++i) cells[0][i] = MM_HUD_MAP_TOP;
    cells[0][i] = MM_HUD_MAP_CORNER;
    for (row = 1; row < MM_HUD_ICON_ROWS; ++row) cells[row][i] = MM_HUD_MAP_SIDE;
    energy = s->energy < 0 ? 0 : s->energy;
    tanks = s->energy_max / MM_ENERGY_PER_TANK;
    if (tanks > MM_HUD_MAX_TANKS) tanks = MM_HUD_MAX_TANKS;
    full = energy / MM_ENERGY_PER_TANK;
    for (i = 0; i < (int)tanks; ++i)
        cells[2][MM_HUD_TANK_COLUMN + i] = (unsigned char)(i < (int)full ? MM_HUD_TANK_FULL : MM_HUD_TANK_EMPTY);
    for (i = 0; i < 4; ++i) cells[3][MM_HUD_ENERGY_COLUMN + i] = (unsigned char)(MM_HUD_ENERGY + i);
    digits(&cells[3][MM_HUD_ENERGY_DIGITS_COLUMN], energy - full * MM_ENERGY_PER_TANK, 2);
    if (s->missiles_max > 0 || s->missiles > 0) {
        icon(cells, MM_HUD_MISSILE_COLUMN, 3,
             s->selected == MM_WEAPON_MISSILE ? MM_HUD_MISSILE_ON : MM_HUD_MISSILE_OFF);
        digits(&cells[3][MM_HUD_MISSILE_COUNT_COLUMN], s->missiles, 3);
    }
    if (s->supers_max > 0 || s->supers > 0) {
        icon(cells, MM_HUD_SUPER_COLUMN, 2,
             s->selected == MM_WEAPON_SUPER ? MM_HUD_SUPER_ON : MM_HUD_SUPER_OFF);
        digits(&cells[3][MM_HUD_SUPER_COUNT_COLUMN], s->supers, 2);
    }
}

int mm_hud_state_equal(const MmHudState *a, const MmHudState *b)
{
    return a->energy == b->energy && a->energy_max == b->energy_max &&
           a->missiles == b->missiles && a->missiles_max == b->missiles_max &&
           a->supers == b->supers && a->supers_max == b->supers_max && a->selected == b->selected;
}
