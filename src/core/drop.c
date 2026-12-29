#include "core/drop.h"
#include "core/enemy.h"

/* Out of 255, per MM_DROP_*. Power bombs do not exist here: like in the original, what she cannot hold does not
   come. The walker is ours. */
static const unsigned char chances[MM_DROP_TABLE_COUNT][MM_DROP_KIND_COUNT] = {
    [MM_ENEMY_WALKER] = {55, 25, 170, 0, 5}, [MM_ENEMY_ZOOMER] = {55, 25, 170, 0, 5}, [MM_ENEMY_SKREE] = {20, 3, 85, 137, 5},
    [MM_ENEMY_RIPPER] = {80, 20, 80, 65, 5}, [MM_ENEMY_ALCOON] = {1, 0, 0, 0, 0}, [MM_ENEMY_WAVER] = {60, 60, 60, 5, 60},
    [MM_ENEMY_MAW] = {80, 80, 80, 5, 5},
    /* The share of the power bomb, which does not exist here, goes to "nothing". */
    [MM_ENEMY_MELLOW] = {30, 70, 80, 70, 5}, [MM_ENEMY_RIO] = {30, 80, 85, 50, 10},
    [MM_ENEMY_SCISER] = {1, 100, 0, 154, 0}, [MM_ENEMY_KIHUNTER] = {50, 30, 80, 85, 10},
    [MM_ENEMY_ZEBBO] = {0, 140, 10, 5, 100}, [MM_ENEMY_TORIZO] = {50, 50, 50, 50, 55}
};

void mm_drop_init(MmDropPool *pool)
{
    int i;
    for (i = 0; i < MM_DROP_MAX; ++i) {
        pool->drops[i].active = 0;
        pool->drops[i].respawn = -1;
    }
    pool->live = pool->critical = 0;
}

int mm_drop_roll(MmDropPool *pool, int enemy, int random, const MmHealth *health, const MmWeapon *weapon)
{
    const unsigned char *chance = chances[enemy];
    unsigned short minor = 0, major = 255, sum = 0;
    int kind, open = 1 << MM_DROP_NOTHING;
    random &= 255;
    if (!random) random = 1;
    if (health->energy < MM_DROP_LOW_ENERGY) pool->critical = 1;
    else if (health->energy >= MM_DROP_SAFE_ENERGY) pool->critical = 0;
    if (pool->critical) open = 1 << MM_DROP_ENERGY | 1 << MM_DROP_BIG_ENERGY;
    else {
        if (health->energy != health->energy_max) open |= 1 << MM_DROP_ENERGY | 1 << MM_DROP_BIG_ENERGY;
        if (weapon->missiles != weapon->missiles_max) open |= 1 << MM_DROP_MISSILE;
        if (weapon->supers != weapon->supers_max) { open |= 1 << MM_DROP_SUPER; major -= chance[MM_DROP_SUPER]; }
    }
    for (kind = 0; kind <= MM_DROP_NOTHING; ++kind) if (open >> kind & 1) minor += chance[kind];
    /* Small and common drops share what the supers leave; those keep their own chance. */
    for (kind = 0; minor && kind <= MM_DROP_NOTHING; ++kind) {
        if (!(open >> kind & 1)) continue;
        sum += (unsigned short)(major * chance[kind]) / minor;
        if (sum >= random) return kind;
    }
    if (open >> MM_DROP_SUPER & 1 && sum + chance[MM_DROP_SUPER] >= random) return MM_DROP_SUPER;
    return MM_DROP_NOTHING;
}

int mm_drop_spawn(MmDropPool *pool, int kind, int x, int y)
{
    int i;
    for (i = 0; i < MM_DROP_MAX; ++i) {
        MmDrop *d = &pool->drops[i];
        if (d->active) continue;
        d->active = 1; d->kind = kind; d->life = MM_DROP_LIFE_TICKS;
        d->respawn = -1;
        d->x = x; d->y = y;
        ++pool->live;
        return i;
    }
    return -1;
}

void mm_drop_tick(MmDropPool *pool)
{
    int i;
    if (!pool->live) return;
    for (i = 0; i < MM_DROP_MAX; ++i)
        if (pool->drops[i].active && --pool->drops[i].life <= 0) { pool->drops[i].active = 0; --pool->live; }
}

static void add(short *amount, short max, int n)
{
    *amount += n;
    if (*amount > max) *amount = max;
}

int mm_drop_collect(MmDropPool *pool, MmRect b, MmHealth *health, MmWeapon *weapon)
{
    int i, taken = 0;
    if (!pool->live) return 0;
    for (i = 0; i < MM_DROP_MAX; ++i) {
        MmDrop *d = &pool->drops[i];
        if (!d->active || d->x - MM_DROP_RADIUS >= b.right || d->x + MM_DROP_RADIUS <= b.left ||
            d->y - MM_DROP_RADIUS >= b.bottom || d->y + MM_DROP_RADIUS <= b.top) continue;
        if (d->kind == MM_DROP_ENERGY) mm_health_heal(health, 5);
        else if (d->kind == MM_DROP_BIG_ENERGY) mm_health_heal(health, 20);
        else if (d->kind == MM_DROP_MISSILE) add(&weapon->missiles, weapon->missiles_max, 2);
        else add(&weapon->supers, weapon->supers_max, 1);
        d->active = 0;
        --pool->live;
        taken |= 1 << d->kind;
    }
    return taken;
}
