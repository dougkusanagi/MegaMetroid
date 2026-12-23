#include "core/item.h"

void mm_progress_init(MmProgress *p)
{
    p->collected = 0;
    p->unequipped = 0;
    /* The original gives the morph ball in Brinstar, which the port does not have yet. */
    p->abilities = 1 << MM_ITEM_MORPH_BALL;
}

int mm_item_collected(const MmProgress *p, int flag)
{
    return (p->collected >> flag & 1) != 0;
}

int mm_has(const MmProgress *p, int kind)
{
    return ((p->abilities & ~p->unequipped) >> kind & 1) != 0;
}

int mm_owned(const MmProgress *p, int kind)
{
    return (p->abilities >> kind & 1) != 0;
}

void mm_toggle(MmProgress *p, int kind)
{
    p->unequipped ^= p->abilities & 1 << kind;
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

void mm_progress_apply(const MmProgress *p, MmBody *b, MmWeapon *w)
{
    int high = mm_has(p, MM_ITEM_HIGH_JUMP);
    b->can_space_jump = mm_has(p, MM_ITEM_SPACE_JUMP);
    b->can_morph = mm_has(p, MM_ITEM_MORPH_BALL);
    b->jump_speed = high ? MM_HIGH_JUMP : MM_JUMP;
    b->wall_jump_speed = high ? MM_HIGH_WALL_JUMP : MM_WALL_JUMP;
    w->upgrades = (mm_has(p, MM_ITEM_CHARGE) ? MM_BEAM_CHARGED : 0) | (mm_has(p, MM_ITEM_ICE) ? MM_BEAM_ICE : 0) |
                  (mm_has(p, MM_ITEM_WAVE) ? MM_BEAM_WAVE : 0);
    if (!(w->upgrades & MM_BEAM_CHARGED)) w->charge = 0;
}

int mm_damage_taken(const MmProgress *p, int damage)
{
    if (mm_has(p, MM_ITEM_VARIA)) damage = (damage + 1) >> 1;
    return damage;
}

int mm_item_touched(const MmItem *item, MmRect b)
{
    return b.left < item->x + MM_ITEM_SIZE && b.right > item->x &&
           b.top < item->y + MM_ITEM_SIZE && b.bottom > item->y;
}
