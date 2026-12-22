#include "core/item.h"

void mm_progress_init(MmProgress *p)
{
    p->collected = 0;
    /* The original gives the morph ball in Brinstar, which the port does not have yet. */
    p->abilities = 1 << MM_ITEM_MORPH_BALL;
}

int mm_item_collected(const MmProgress *p, int flag)
{
    return (p->collected >> flag & 1) != 0;
}

int mm_has(const MmProgress *p, int kind)
{
    return (p->abilities >> kind & 1) != 0;
}

int mm_item_collect(MmProgress *p, const MmItem *item, MmHealth *health, MmWeapon *weapon)
{
    if (mm_item_collected(p, item->flag)) return 0;
    p->collected |= 1UL << item->flag;
    switch (item->kind) {
    case MM_ITEM_ENERGY_TANK: mm_health_add_tank(health); break;
    case MM_ITEM_MISSILE_TANK:
        weapon->missiles_max += MM_TANK_MISSILES;
        weapon->missiles += MM_TANK_MISSILES;
        break;
    case MM_ITEM_SUPER_TANK:
        weapon->supers_max += MM_TANK_SUPERS;
        weapon->supers += MM_TANK_SUPERS;
        break;
    default: p->abilities |= 1 << item->kind; break;
    }
    return 1;
}

int mm_item_touched(const MmItem *item, MmRect b)
{
    return b.left < item->x + MM_ITEM_SIZE && b.right > item->x &&
           b.top < item->y + MM_ITEM_SIZE && b.bottom > item->y;
}
