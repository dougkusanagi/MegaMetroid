#include "core/effect.h"

/* Last tick of each drawing, as in the instruction lists of the original. */
static const unsigned char smoke[4] = {4, 8, 12, 16}, blast[MM_EFFECT_FRAMES] = {3, 6, 9, 12, 15, 18},
    super[MM_EFFECT_FRAMES] = {5, 10, 15, 20, 25, 30},
    death[MM_EFFECT_FRAMES] = {4, 10, 15, 20, 25, 31};

static int life(int kind)
{
    return kind == MM_EFFECT_SMOKE ? smoke[3] : kind == MM_EFFECT_EXPLOSION ? blast[5] :
           kind == MM_EFFECT_SUPER_EXPLOSION ? super[5] :
           kind == MM_EFFECT_DEATH ? death[5] : MM_BIG_DEATH_TICKS;
}

void mm_effects_init(MmEffects *pool)
{
    int i;
    for (i = 0; i < MM_EFFECT_MAX; ++i) pool->effects[i].kind = MM_EFFECT_NONE;
    pool->live = 0;
}

int mm_effect_add(MmEffects *pool, int kind, int x, int y, int enemy)
{
    int i, slot = -1, age = -1;
    MmEffect *e;
    for (i = 0; i < MM_EFFECT_MAX; ++i) {
        e = &pool->effects[i];
        if (e->kind == MM_EFFECT_NONE) { slot = i; break; }
        if (kind != MM_EFFECT_SMOKE && e->kind == MM_EFFECT_SMOKE && e->age > age) { slot = i; age = e->age; }
    }
    if (slot < 0) return -1;
    e = &pool->effects[slot];
    if (e->kind == MM_EFFECT_NONE) ++pool->live;
    e->kind = kind; e->x = x; e->y = y; e->age = 0; e->enemy = enemy;
    return slot;
}

int mm_effects_tick(MmEffects *pool)
{
    int i, ended = 0;
    if (!pool->live) return 0;
    for (i = 0; i < MM_EFFECT_MAX; ++i) {
        MmEffect *e = &pool->effects[i];
        if (e->kind == MM_EFFECT_NONE || ++e->age < life(e->kind)) continue;
        if (e->kind >= MM_EFFECT_DEATH) ended |= 1 << i;
        e->kind = MM_EFFECT_NONE;
        --pool->live;
    }
    return ended;
}

int mm_effect_frame(const MmEffect *e)
{
    const unsigned char *last = e->kind == MM_EFFECT_SMOKE ? smoke : e->kind == MM_EFFECT_DEATH ? death :
                                e->kind == MM_EFFECT_SUPER_EXPLOSION ? super : blast;
    int frame = 0;
    while (e->age >= last[frame]) ++frame;
    return frame;
}
