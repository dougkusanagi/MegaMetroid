#include "core/watcher.h"

static int within(int a, int b, int reach) { int d = a - b; return (d < 0 ? -d : d) < reach; }

void mm_glow_init(MmGlow *g) { g->ticks = MM_GLOW_TICKS; g->next = 0; g->step = -1; }

void mm_glow_tick(MmGlow *g)
{
    if (--g->ticks) return;
    g->ticks = MM_GLOW_TICKS;
    g->step = g->next < 4 ? g->next : 7 - g->next;
    g->next = (g->next + 1) & 7;
}

int mm_face_tick(MmFace *f, int x, int y)
{
    if (f->ticks) {
        if (f->ticks <= MM_FACE_TURN_TICKS + MM_FACE_HALF_TICKS) ++f->ticks;
        return 0;
    }
    if (!within(x, f->x, MM_FACE_REACH) || !within(y, f->y, MM_FACE_REACH) || (x < f->x) != (f->side < 0)) return 0;
    f->ticks = 1;
    return 1;
}

int mm_face_drawing(const MmFace *f)
{
    return f->ticks <= MM_FACE_TURN_TICKS ? 0 : f->ticks <= MM_FACE_TURN_TICKS + MM_FACE_HALF_TICKS ? 1 : 2;
}

int mm_angle(int dx, int dy)
{
    /* Arc tangent of n/32, 256 a turn. */
    static const unsigned char arc[33] = {
        0, 1, 3, 4, 5, 6, 8, 9, 10, 11, 12, 13, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 25, 26, 27, 28, 29, 29, 30, 31, 31, 32
    };
    unsigned short w = dx < 0 ? -dx : dx, h = dy < 0 ? -dy : dy, angle;
    if (!w && !h) return 0;
    /* Both fit in 11 bits: rooms are up to 4096 px and she is near. */
    angle = w <= h ? arc[(unsigned short)(w << 5) / h] : 64 - arc[(unsigned short)(h << 5) / w];
    if (dy > 0) angle = 128 - angle;
    return dx < 0 ? -angle & 255 : angle;
}

void mm_eye_init(MmEye *e, int x, int y)
{
    e->x = x; e->y = y;
    e->state = MM_EYE_WAITING;
    e->ticks = e->light = e->dimming = 0;
    e->closing = -1;
    e->angle = 64;
}

int mm_eye_tick(MmEye *e, int x, int y)
{
    if (e->dimming) --e->dimming;
    if (e->closing >= 0 && ++e->closing >= 61) e->closing = -1;
    switch (e->state) {
    case MM_EYE_WAITING:
        if (!within(x, e->x, MM_EYE_WAKE_REACH) || !within(y, e->y, MM_EYE_WAKE_REACH)) return 0;
        e->state = MM_EYE_WAKING;
        e->ticks = MM_EYE_WAKE_TICKS;
        e->closing = -1;
        return 0;
    case MM_EYE_WAKING:
        if (--e->ticks) return 0;
        e->state = MM_EYE_ACTIVE;
        e->light = e->dimming = 0;
        e->angle = mm_angle(x - e->x, y - e->y);
        return 1;
    case MM_EYE_ACTIVE:
        if (!within(x, e->x, MM_EYE_FOLLOW_REACH) || !within(y, e->y, MM_EYE_WAKE_REACH)) {
            e->state = MM_EYE_LOSING;
            e->ticks = MM_EYE_WAKE_TICKS;
            e->closing = 0;
            e->dimming = MM_EYE_DIM_TICKS;
            return -1;
        }
        /* Past the opening, the light swings between yellow and orange every 16 ticks. */
        if (++e->light >= MM_EYE_LIGHT_TICKS + 16) e->light = MM_EYE_LIGHT_TICKS;
        e->angle = mm_angle(x - e->x, y - e->y);
        return 0;
    default:
        if (!--e->ticks) e->state = MM_EYE_WAITING;
        return 0;
    }
}

int mm_eye_drawing(const MmEye *e)
{
    if (e->state == MM_EYE_ACTIVE) return e->angle >> 4;
    /* Half open, looking ahead (to the right) and half open again. */
    if (e->closing >= 0) return e->closing < 8 || e->closing >= 56 ? MM_EYE_HALF : 4;
    return MM_EYE_CLOSED;
}

int mm_eye_light(const MmEye *e, int *green)
{
    if (e->state == MM_EYE_ACTIVE) {
        short swing = e->light - MM_EYE_LIGHT_TICKS;
        if (swing < 0) return *green = (e->light >> 1) + 1;
        if (swing > 8) swing = 16 - swing;
        *green = 4 - ((swing + 2) >> 2);
        return 4;
    }
    return *green = (e->dimming + 2) >> 2;
}
