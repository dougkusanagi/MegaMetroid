#include "core/ship.h"

void mm_ship_init(MmShip *s) { s->state = MM_SHIP_IDLE; s->ticks = s->sink = s->arriving = 0; }

static void enter(MmShip *s, int state) { s->state = (short)state; s->ticks = 0; }

void mm_ship_board(MmShip *s) { mm_ship_init(s); enter(s, MM_SHIP_OPENING); }

void mm_ship_arrive(MmShip *s)
{
    mm_ship_init(s);
    s->sink = MM_SHIP_DEPTH;
    s->arriving = 1;
    enter(s, MM_SHIP_OPENING_OUT);
}

int mm_ship_tick(MmShip *s, int full)
{
    int first = !s->ticks++;
    switch (s->state) {
    case MM_SHIP_OPENING: case MM_SHIP_OPENING_OUT:
        if (s->ticks >= MM_SHIP_HATCH_TICKS) enter(s, s->state + 1);
        return first ? MM_SHIP_EVENT_OPENS : 0;
    case MM_SHIP_LOWERING:
        s->sink += MM_SHIP_SPEED;
        if (s->sink >= MM_SHIP_DEPTH) { s->sink = MM_SHIP_DEPTH; enter(s, MM_SHIP_SHUTTING); }
        return 0;
    case MM_SHIP_SHUTTING:
        if (s->ticks >= MM_SHIP_HATCH_TICKS) enter(s, MM_SHIP_INSIDE);
        return first ? MM_SHIP_EVENT_SHUTS : 0;
    case MM_SHIP_INSIDE:
        if (!full) return MM_SHIP_EVENT_REFILL;
        enter(s, MM_SHIP_OPENING_OUT);
        return MM_SHIP_EVENT_SAVE;
    case MM_SHIP_RAISING:
        s->sink -= s->arriving ? MM_SHIP_SPEED / 2 : MM_SHIP_SPEED;
        if (s->sink <= 0) { s->sink = 0; enter(s, MM_SHIP_SHUTTING_OUT); }
        return 0;
    case MM_SHIP_SHUTTING_OUT:
        if (s->ticks >= MM_SHIP_HATCH_TICKS) {
            int save = s->arriving;
            mm_ship_init(s);
            return save ? MM_SHIP_EVENT_SAVE : 0;
        }
        return first ? MM_SHIP_EVENT_SHUTS : 0;
    }
    return 0;
}

/* Ticks of each drawing on the way open; the last stays. On the way back, the same from its end. */
int mm_ship_hatch(const MmShip *s)
{
    static const unsigned char until[MM_SHIP_HATCH_FRAMES - 1] = {48, 56, 64, 88, 96, 103, 109, 114, 118};
    static const unsigned char back[MM_SHIP_HATCH_FRAMES - 1] = {4, 9, 15, 22, 30, 54, 62, 70, 78};
    int i;
    switch (s->state) {
    case MM_SHIP_OPENING: case MM_SHIP_OPENING_OUT:
        for (i = 0; i < MM_SHIP_HATCH_FRAMES - 1 && s->ticks >= until[i]; ++i);
        return i;
    case MM_SHIP_LOWERING: case MM_SHIP_RAISING: return MM_SHIP_HATCH_FRAMES - 1;
    case MM_SHIP_SHUTTING: case MM_SHIP_SHUTTING_OUT:
        for (i = 0; i < MM_SHIP_HATCH_FRAMES - 2 && s->ticks >= back[i]; ++i);
        return s->ticks >= back[MM_SHIP_HATCH_FRAMES - 3] ? 0 : MM_SHIP_HATCH_FRAMES - 2 - i;
    }
    return 0;
}
