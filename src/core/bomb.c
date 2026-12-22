#include "core/bomb.h"

void mm_bombs_init(MmBombs *b)
{
    int i;
    for (i = 0; i < MM_BOMB_MAX; ++i) b->bombs[i].fuse = b->bombs[i].blast = 0;
    b->cooldown = b->laid = 0;
}

int mm_bomb_bursting(const MmBomb *bomb) { return bomb->blast == MM_BOMB_BLAST_TICKS; }

MmRect mm_bomb_rect(const MmBomb *bomb)
{
    MmRect r = {bomb->x - MM_BOMB_RADIUS, bomb->y - MM_BOMB_RADIUS,
                bomb->x + MM_BOMB_RADIUS, bomb->y + MM_BOMB_RADIUS};
    return r;
}

void mm_bombs_tick(MmBombs *b, MmBody *body, int lay)
{
    int i, x = mm_pixel(body->x), y = mm_pixel(body->y);
    int cx = x + (body->hitbox.left + body->hitbox.right) / 2;
    int cy = y + (body->hitbox.top + body->hitbox.bottom) / 2;
    MmBomb *slot = 0;
    b->laid = 0;
    if (b->cooldown) --b->cooldown;
    for (i = 0; i < MM_BOMB_MAX; ++i) {
        MmBomb *bomb = &b->bombs[i];
        if (bomb->blast) --bomb->blast;
        else if (bomb->fuse && !--bomb->fuse) {
            MmRect r;
            bomb->blast = MM_BOMB_BLAST_TICKS;
            r = mm_bomb_rect(bomb);
            if (body->ball && !body->stun &&
                x + body->hitbox.left < r.right && x + body->hitbox.right > r.left &&
                y + body->hitbox.top < r.bottom && y + body->hitbox.bottom > r.top)
                mm_body_bomb_jump(body, cx < bomb->x ? -1 : cx > bomb->x);
        }
        if (!bomb->fuse && !bomb->blast) slot = bomb;
    }
    if (!lay || !body->ball || b->cooldown || !slot) return;
    slot->x = cx; slot->y = cy;
    slot->fuse = MM_BOMB_FUSE_TICKS;
    b->cooldown = MM_BOMB_COOLDOWN;
    b->laid = 1;
}
