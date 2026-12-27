#include "core/enemy.h"
#include "core/projectile.h"

/* A walker turns before the front foot leaves the floor. The probe is the one pixel just below
   and ahead of the hitbox: solid floor keeps it walking, empty air turns it around. */
static int ledge_ahead(const MmWorld *w, const MmEnemy *e, int dir)
{
    int x = mm_pixel(e->x), y = mm_pixel(e->y);
    int px = dir > 0 ? x + e->hitbox.right : x + e->hitbox.left - 1;
    MmRect probe;
    probe.left = px;
    probe.right = px + 1;
    probe.top = y + e->hitbox.bottom;
    probe.bottom = probe.top + 1;
    return !mm_rect_blocked(w, probe);
}

/* Generic ground enemy: gravity, walls, slopes and ledges through mm_move. No room uses it. */
static void walker(const MmWorld *w, const MmBody *player, MmEnemy *e)
{
    (void)player;
    MmBody body = {0};
    int dir = e->facing_left ? -1 : 1;
    if (e->grounded && ledge_ahead(w, e, dir)) {
        e->facing_left = !e->facing_left;
        dir = -dir;
    }
    if (!e->grounded) {
        e->vy += MM_GRAVITY;
        if (e->vy > MM_MAX_FALL) e->vy = MM_MAX_FALL;
    }
    body.x = e->x;
    body.y = e->y;
    body.vx = dir * mm_enemy_defs[e->kind].speed;
    body.vy = e->vy;
    body.hitbox = e->hitbox;
    body.grounded = e->grounded;
    mm_move(w, &body);
    e->x = body.x;
    e->y = body.y;
    e->vx = body.vx;
    e->vy = body.vy;
    e->grounded = body.grounded;
    if (!body.vx) e->facing_left = !e->facing_left;
}

/* Moves up to (dx, dy), one axis at a time in use, stopping flush against the first wall. Only the
   advancing edge is tested, so an enemy that starts inside a wall can still leave it. */
static int slide(const MmWorld *w, MmEnemy *e, int dx, int dy)
{
    short x = mm_pixel(e->x), y = mm_pixel(e->y);
    short step = dx + dy < 0 ? -1 : 1, n = dx ? mm_pixel(e->x + dx) - x : mm_pixel(e->y + dy) - y, k;
    MmRect r = {x + e->hitbox.left, y + e->hitbox.top, x + e->hitbox.right, y + e->hitbox.bottom};
    if (n < 0) n = -n;
    if (dx > 0) { r.left = r.right; r.right += n; } else if (dx < 0) { r.right = r.left; r.left -= n; }
    if (dy > 0) { r.top = r.bottom; r.bottom += n; } else if (dy < 0) { r.bottom = r.top; r.top -= n; }
    /* A crawler moves a pixel or two and is against its surface most of the time: straight to the pixels. */
    if (!n || (n > 2 && !mm_rect_blocked(w, r))) { e->x += dx; e->y += dy; return 0; }
    for (k = 0; k < n; ++k) {
        if (dx > 0) { r.left = x + e->hitbox.right + k; r.right = r.left + 1; }
        else if (dx < 0) { r.right = x + e->hitbox.left - k; r.left = r.right - 1; }
        else if (dy > 0) { r.top = y + e->hitbox.bottom + k; r.bottom = r.top + 1; }
        else { r.bottom = y + e->hitbox.top - k; r.top = r.bottom - 1; }
        if (mm_rect_blocked(w, r)) break;
    }
    if (k == n) { e->x += dx; e->y += dy; return 0; }
    if (step < 0) k = -k;
    if (dx) e->x = (x + k) * MM_UNIT; else e->y = (y + k) * MM_UNIT;
    return 1;
}

/* Skree hangs until Samus passes near its column, prepares, then dives fast, steering slowly toward
   her. It burrows where it meets the floor and disappears. Walls do not stop the steering. */
static void skree(const MmWorld *w, const MmBody *player, MmEnemy *e)
{
    int distance = mm_pixel(player->x) + (player->hitbox.left + player->hitbox.right) / 2
                 - mm_pixel(e->x) - (e->hitbox.left + e->hitbox.right) / 2;
    if (e->state == MM_ENEMY_STATE_IDLE) {
        if (distance > -MM_SKREE_SIGHT && distance < MM_SKREE_SIGHT) {
            e->state = MM_ENEMY_STATE_PREPARE;
            e->timer = MM_SKREE_PREPARE_TICKS;
        }
    } else if (e->state == MM_ENEMY_STATE_PREPARE) {
        if (--e->timer <= 0) { e->state = MM_ENEMY_STATE_ATTACK; e->age = -1; } /* The dive animation starts over. */
    } else if (e->state == MM_ENEMY_STATE_ATTACK) {
        int y = mm_pixel(e->y) + e->hitbox.bottom;
        MmRect ahead = {mm_pixel(e->x) + e->hitbox.left, y, mm_pixel(e->x) + e->hitbox.right, y + MM_SKREE_DIVE_Y};
        if (mm_rect_blocked(w, ahead)) {
            e->state = MM_ENEMY_STATE_BURROW;
            e->timer = MM_SKREE_BURROW_TICKS;
        } else {
            e->y += MM_SKREE_DIVE_Y * MM_UNIT;
            e->x += distance > 0 ? MM_UNIT : -MM_UNIT;
        }
    } else if (--e->timer <= 0) e->active = 0;
    else e->y += MM_UNIT;
}

/* The original stands a crawler on a slope with the middle of its body; the box here rests on a corner, up to
   half its width away. This is how far the surface under (or over) the middle is from the box, in pixels. */
static int slope_gap(const MmWorld *w, MmEnemy *e)
{
    short left = mm_pixel(e->x) + e->hitbox.left, right = mm_pixel(e->x) + e->hitbox.right - 1;
    short middle = (short)(left + right + 1) >> 1, floor = e->back == MM_BACK_UP, reach = (short)(right - left + 1) >> 1;
    short edge = mm_pixel(e->y) + (floor ? e->hitbox.bottom : e->hitbox.top - 1), row = edge >> 3, next = floor ? 1 : -1;
    short up = floor ? 2 : 4, down = floor ? 3 : 5; /* The slopes that push from the right and from the left. */
    short across = middle & 7, deep = floor ? edge & 7 : 7 - (edge & 7), gap, near, far, tile = 1;
    e->flat = 0;
    /* The box may still be a pixel or two from the surface, which is then in the next row. */
    for (gap = 0; gap < 2; ++gap) {
        near = mm_tile(w, left >> 3, row + (gap ? next : 0)); far = mm_tile(w, right >> 3, row + (gap ? next : 0));
        tile = mm_tile(w, middle >> 3, row + (gap ? next : 0));
        if (near == down || far == up || tile == up || tile == down) break;
        if (deep < 6) return 0;
    }
    if (gap == 2) return 0;
    e->flat = -1;
    if (gap) tile = mm_tile(w, middle >> 3, row);
    /* deep is how far into the tile the edge is, and starts where the surface of the tile does. */
    for (gap = 0; gap < reach; deep = 0) {
        short starts = tile == 1 ? 8 : tile == up ? 7 - across : tile == down ? across : 0;
        if (starts > deep) gap += starts - deep;
        if (starts < 8) break;
        row += next;
        tile = mm_tile(w, middle >> 3, row);
    }
    if (gap > reach) gap = reach;
    return floor ? gap : -gap;
}

/* flat is 1 on a way known to be flat, -1 next to a slope and 0 when it has yet to be looked at.
   Notes how far it can go, in the tiles it already covers, when they are open and nothing but open and solid tiles
   touch the edge it is pushed against. Until then there is nothing to test again. */
static void note_flat(const MmWorld *w, MmEnemy *e, int vertical, int push)
{
    short x = mm_pixel(e->x), y = mm_pixel(e->y), outer, first, last, k;
    MmRect r = {x + e->hitbox.left, y + e->hitbox.top, x + e->hitbox.right, y + e->hitbox.bottom};
    e->flat = 0;
    if (vertical) {
        outer = (push > 0 ? r.right : r.left - 1) >> 3;
        first = r.top >> 3; last = (short)(r.bottom - 1) >> 3;
        r.top = first << 3; r.bottom = (last << 3) + 8;
        e->flat_from = r.top - e->hitbox.top; e->flat_to = r.bottom - e->hitbox.bottom;
    } else {
        outer = (push > 0 ? r.bottom : r.top - 1) >> 3;
        first = r.left >> 3; last = (short)(r.right - 1) >> 3;
        r.left = first << 3; r.right = (last << 3) + 8;
        e->flat_from = r.left - e->hitbox.left; e->flat_to = r.right - e->hitbox.right;
    }
    if (e->flat_from == e->flat_to || mm_rect_blocked(w, r)) return;
    for (k = first; k <= last; ++k) if ((vertical ? mm_tile(w, outer, k) : mm_tile(w, k, outer)) > 1) return;
    e->flat = 1;
}

/* Going down a slope takes it as far from the surface as the push that has just brought it back, so nothing stopped
   that push: the surface is right there. Without this it would take every step for the end of the floor and turn. */
static int slope_below(const MmWorld *w, MmEnemy *e, int push)
{
    int y = e->y;
    if (slide(w, e, 0, push)) return 1;
    e->y = y;
    return 0;
}

/* The Zoomer goes around whatever it is on. One speed pushes it against the surface and the
   other one moves it along it; an inside corner reverses the push, an outside corner reverses the
   travel, and the two axes swap roles. After four corners in a row without a surface it falls. */
static void crawl(const MmWorld *w, MmEnemy *e)
{
    int vertical = e->back == MM_BACK_RIGHT || e->back == MM_BACK_LEFT; /* On a wall, moving up or down. */
    int push = vertical ? e->vx : e->vy, along = vertical ? e->vy : e->vx, before;
    if (e->state == MM_ENEMY_STATE_ATTACK) { /* Falling; timer is its speed. */
        if (slide(w, e, 0, e->timer ? e->timer : 1)) { e->state = MM_ENEMY_STATE_IDLE; e->timer = e->turns = 0; }
        else if (e->timer < MM_CRAWL_MAX_FALL) e->timer += MM_CRAWL_GRAVITY;
        return;
    }
    if (e->flat > 0) {
        int next = (vertical ? e->y : e->x) + along;
        short pixel = mm_pixel(next);
        if (pixel >= e->flat_from && pixel <= e->flat_to) {
            if (vertical) e->y = next; else e->x = next;
            return;
        }
        e->grounded = e->flat = 0;
    }
    push += push < 0 ? -MM_UNIT : MM_UNIT;
    if (!e->grounded && !slide(w, e, vertical ? push : 0, vertical ? 0 : push) && (vertical || !slope_below(w, e, push))) {
        if (++e->turns >= MM_CRAWL_TURNS) { e->state = MM_ENEMY_STATE_ATTACK; e->timer = 0; return; }
        along = -along;
        if (vertical) e->vy = along; else e->vx = along;
        /* The surface is now behind the way it was going. */
        if (vertical) e->back = along < 0 ? MM_BACK_DOWN : MM_BACK_UP;
        else e->back = along < 0 ? MM_BACK_RIGHT : MM_BACK_LEFT;
        return;
    }
    e->turns = 0;
    if (!e->grounded && !e->flat) note_flat(w, e, vertical, push);
    e->grounded = 1;
    before = mm_pixel(vertical ? e->y : e->x);
    if (!vertical) { /* Slopes take 3/4 of the speed and move it a pixel at a time away from them. */
        int floor = e->back == MM_BACK_UP, tile = mm_tile(w, (mm_pixel(e->x) + (e->hitbox.left + e->hitbox.right) / 2) / MM_TILE,
            (mm_pixel(e->y) + (floor ? e->hitbox.bottom - 1 : e->hitbox.top)) / MM_TILE);
        if (floor ? tile == 2 || tile == 3 : tile == 4 || tile == 5) along = along * 3 / 4;
    }
    if (slide(w, e, vertical ? 0 : along, vertical ? along : 0)) {
        e->grounded = e->flat = 0;
        if (!vertical) {
            int y = e->y;
            e->y += e->back == MM_BACK_UP ? -MM_UNIT : MM_UNIT;
            if (!slide(w, e, along < 0 ? -MM_UNIT : MM_UNIT, 0)) return;
            e->y = y;
        }
        if (vertical) { e->vx = -e->vx; e->back = along < 0 ? MM_BACK_DOWN : MM_BACK_UP; }
        else { e->vy = -e->vy; e->back = along < 0 ? MM_BACK_RIGHT : MM_BACK_LEFT; }
    } else if (mm_pixel(vertical ? e->y : e->x) != before) {
        e->grounded = 0;
    }
}

static void crawler(const MmWorld *w, const MmBody *player, MmEnemy *e)
{
    short x = mm_pixel(e->x), y = mm_pixel(e->y);
    (void)player;
    crawl(w, e);
    if (e->back == MM_BACK_RIGHT || e->back == MM_BACK_LEFT) { e->gap = 0; if (e->flat < 0) e->flat = 0; }
    else if (e->flat > 0) e->gap = 0;
    else if (mm_pixel(e->x) != x || mm_pixel(e->y) != y) e->gap = slope_gap(w, e);
    /* Between a slope and a wall it slides to its new place instead of jumping there; on a wall, as long as it
       is ahead of the box, it waits for it, or it would step back. */
    if (e->sink != e->gap) {
        short step = e->sink < e->gap ? 1 : -1;
        if ((e->back == MM_BACK_RIGHT || e->back == MM_BACK_LEFT) && (step < 0) == (e->vy > 0)) step = y - mm_pixel(e->y);
        e->sink += step;
    }
}

/* Ripper flies horizontally at a fixed height and reverses at walls. */
static void ripper(const MmWorld *w, const MmBody *player, MmEnemy *e)
{
    int speed = mm_enemy_defs[e->kind].speed;
    (void)player;
    if (slide(w, e, e->facing_left ? -speed : speed, 0)) e->facing_left = !e->facing_left;
}

/* Waver flies on a wave, turns at walls and mirrors the wave at floors and ceilings. It spins just
   before each end of the wave. */
static void waver(const MmWorld *w, const MmBody *player, MmEnemy *e)
{
    int speed = mm_enemy_defs[e->kind].speed, phase = e->angle & 0x7F, dy;
    (void)player;
    if (slide(w, e, e->facing_left ? -speed : speed, 0)) e->facing_left = !e->facing_left;
    else {
        /* Whole pixels of 4 * sine, as the original's 8-bit product gives them; up in the first half. */
        dy = phase < 11 || phase > 117 ? 0 : phase < 22 || phase > 106 ? 1 : phase < 35 || phase > 93 ? 2 : 3;
        if (dy && slide(w, e, 0, (e->angle < 0x80 ? -dy : dy) * MM_UNIT)) e->angle = (e->angle + 0x80) & 0xFF;
        else e->angle = (e->angle + 2) & 0xFF;
    }
    if (e->timer) --e->timer;
    if ((e->angle & 0x7F) == 0x38) e->timer = MM_WAVER_SPIN_TICKS;
}

static void alcoon_state(MmEnemy *e, int state, int vy)
{
    e->state = state;
    e->vy = vy;
    e->timer = 0;
}

/* Alcoon jumps out of the ground when Samus gets near, lands on it, walks toward her and spits three
   fireballs after a few steps. It never turns to follow her, only at walls. Away from home it goes back. */
static void alcoon(const MmWorld *w, const MmBody *player, MmEnemy *e)
{
    int distance = mm_pixel(player->x) + (player->hitbox.left + player->hitbox.right) / 2
                 - mm_pixel(e->x) - (e->hitbox.left + e->hitbox.right) / 2;
    int away = mm_pixel(e->x - e->home_x), dx;
    if (e->land_y < 0) { /* The ground above it: up through the solid, down from the top of the jump. */
        MmEnemy probe = *e;
        for (probe.vy = -MM_ALCOON_JUMP; probe.vy < 0; probe.vy += MM_ALCOON_GRAVITY) probe.y += probe.vy;
        while (probe.y < e->y && !slide(w, &probe, 0, MM_TILE * MM_UNIT)) {} /* Tile by tile: it only pays for pixels at the end. */
        e->land_y = mm_pixel(probe.y);
    }
    switch (e->state) {
    case MM_ALCOON_WAIT: {
        int height = mm_pixel(player->y) + (player->hitbox.top + player->hitbox.bottom) / 2
                   - e->land_y - (e->hitbox.top + e->hitbox.bottom) / 2;
        if (height <= -MM_ALCOON_SIGHT_Y || height >= MM_ALCOON_SIGHT_Y ||
            distance <= -MM_ALCOON_SIGHT_X || distance >= MM_ALCOON_SIGHT_X) return;
        e->facing_left = distance < 0;
        alcoon_state(e, MM_ALCOON_RISE, -MM_ALCOON_JUMP);
        return;
    }
    case MM_ALCOON_RISE:
        e->y += e->vy;
        if ((e->vy += MM_ALCOON_GRAVITY) >= 0) e->state = MM_ALCOON_FALL;
        return;
    case MM_ALCOON_FALL:
        if (e->vy && slide(w, e, 0, e->vy)) {
            e->facing_left = distance < 0;
            alcoon_state(e, MM_ALCOON_WALK, 0);
            e->turns = 1; /* Steps to go before it spits. */
        } else e->vy += MM_ALCOON_GRAVITY;
        return;
    case MM_ALCOON_WALK:
        slide(w, e, 0, 2 * MM_UNIT);
        if (away <= -MM_ALCOON_RANGE || away >= MM_ALCOON_RANGE) { alcoon_state(e, MM_ALCOON_HIDE, -MM_ALCOON_HOP); return; }
        if (!e->turns && (distance < 0) == (e->facing_left != 0)) { alcoon_state(e, MM_ALCOON_SPIT, 0); return; }
        if (e->timer % MM_ALCOON_STEP_TICKS == 0) {
            if (e->timer == 3 * MM_ALCOON_STEP_TICKS && e->turns) --e->turns;
            dx = e->facing_left ? -MM_ALCOON_STEP : MM_ALCOON_STEP;
            if (slide(w, e, dx, 0)) { /* A wall, or a ramp that lifts it as much as it advances. */
                int y = e->y;
                slide(w, e, 0, -MM_ALCOON_STEP);
                if (slide(w, e, dx, 0)) { e->y = y; e->facing_left = !e->facing_left; e->timer = 0; }
            }
        }
        if (++e->timer == 4 * MM_ALCOON_STEP_TICKS) e->timer = 0;
        return;
    case MM_ALCOON_SPIT:
        ++e->timer;
        if (e->timer % MM_ALCOON_SHOT_TICKS == 0 && e->timer <= 3 * MM_ALCOON_SHOT_TICKS) e->spit = e->timer / MM_ALCOON_SHOT_TICKS;
        if (e->timer == MM_ALCOON_SPIT_TICKS) { alcoon_state(e, MM_ALCOON_WALK, 0); e->turns = -1; } /* mm_enemy_tick draws the number. */
        return;
    default: /* Back into the ground, and to where it started. */
        e->y += e->vy;
        e->vy += MM_ALCOON_GRAVITY;
        if (e->vy > 0 && e->y >= e->home_y) { e->x = e->home_x; e->y = e->home_y; alcoon_state(e, MM_ALCOON_WAIT, 0); }
    }
}


static void throw_one(MmEnemyPool *pool, const MmEnemy *e, int kind, int x, int y, int vx, int vy)
{
    int i;
    for (i = 0; i < MM_FIREBALL_MAX; ++i) {
        MmFireball *f = &pool->fireballs[i];
        if (f->active) continue;
        f->x = e->x + ((e->hitbox.left + e->hitbox.right) / 2 + x) * MM_UNIT;
        f->y = e->y + ((e->hitbox.top + e->hitbox.bottom) / 2 + y) * MM_UNIT;
        f->vx = vx; f->vy = vy;
        f->kind = (short)kind;
        f->active = 1;
        f->age = 0;
        ++pool->flying;
        return;
    }
}

/* From the mouth, 16 px ahead of the center and 12 above it. */
static void spit(MmEnemyPool *pool, const MmEnemy *e)
{
    int side = e->facing_left ? -1 : 1;
    throw_one(pool, e, MM_THROWN_FIRE, side * 16, -12, side * MM_FIREBALL_SPEED,
              e->spit == 2 ? -MM_FIREBALL_CLIMB : e->spit == 3 ? MM_FIREBALL_CLIMB : 0);
}

void mm_skree_chips(MmEnemyPool *pool, const MmEnemy *e)
{
    throw_one(pool, e, MM_THROWN_CHIP, 6, 0, 320, -769);
    throw_one(pool, e, MM_THROWN_CHIP, 6, 0, 96, -1025);
    throw_one(pool, e, MM_THROWN_CHIP, -6, 0, -320, -769);
    throw_one(pool, e, MM_THROWN_CHIP, -6, 0, -96, -1025);
}

/* Acid waits at the mouth, flies in an arc and splashes on the floor. */
static void acid(const MmWorld *w, MmFireball *f)
{
    if (f->kind == MM_THROWN_SPLASH) {
        if (f->age >= MM_ACID_SPLASH_TICKS) f->active = 0;
        return;
    }
    if (f->age < MM_ACID_MOUTH_TICKS) return;
    if (f->age == MM_ACID_MOUTH_TICKS) f->x += f->vx > 0 ? 19 * MM_UNIT : -19 * MM_UNIT;
    f->y += f->vy;
    if (mm_rect_blocked(w, mm_fireball_rect(f))) {
        if (f->vy <= 0) { f->active = 0; return; }
        f->y -= f->vy; /* Back above the floor it splashes on. */
        f->kind = MM_THROWN_SPLASH; f->age = 0; f->vx = f->vy = 0;
        return;
    }
    f->x += f->vx;
    if (mm_rect_blocked(w, mm_fireball_rect(f))) { f->x -= f->vx; f->vx = 0; }
    if (f->vy < MM_ACID_MAX_FALL) f->vy += MM_ACID_GRAVITY;
}

static void fireballs(const MmWorld *w, MmEnemyPool *pool, const MmRect *view)
{
    int i;
    if (!pool->flying) return;
    pool->flying = 0;
    for (i = 0; i < MM_FIREBALL_MAX; ++i) {
        MmFireball *f = &pool->fireballs[i];
        if (!f->active) continue;
        ++f->age;
        if (f->kind >= MM_THROWN_ACID) {
            acid(w, f);
            pool->flying += f->active;
            continue;
        }
        f->y += f->vy;
        f->x += f->vx;
        if (f->kind == MM_THROWN_CHIP) {
            int x = mm_pixel(f->x), y = mm_pixel(f->y);
            f->vy += MM_CHIP_GRAVITY;
            if (view ? x < view->left || x > view->right || y < view->top || y > view->bottom : f->age > 120) f->active = 0;
            else ++pool->flying;
            continue;
        }
        if (mm_rect_blocked(w, mm_fireball_rect(f))) { f->active = 0; continue; }
        ++pool->flying;
        if (f->vx > MM_FIREBALL_MIN_SPEED) f->vx -= MM_FIREBALL_BRAKE;
        else if (f->vx < -MM_FIREBALL_MIN_SPEED) f->vx += MM_FIREBALL_BRAKE;
    }
}

/* Magnitude of the original's 16-bit sine, upper byte, for a quarter of a turn. */
static const unsigned char sines[65] = {
    0, 3, 6, 9, 12, 15, 18, 21, 24, 28, 31, 34, 37, 40, 43, 46, 48, 51, 54, 57, 60, 63, 65, 68, 71, 73, 76, 78,
    81, 83, 85, 88, 90, 92, 94, 96, 98, 100, 102, 104, 106, 108, 109, 111, 112, 114, 115, 117, 118, 119, 120, 121,
    122, 123, 124, 124, 125, 126, 126, 127, 127, 127, 127, 127, 127
};
/* 16.16 speeds of the maw's swing, faster each tick; the original's table, with its two odd entries. */
static const int swing_speeds[] = {
    0, 265, 795, 1590, 2650, 3975, 5565, 7420, 9540, 11925, 14575, 17490, 20670, 24115, 27825, 31800, 36040,
    40545, 45315, 50350, 55650, 61215, 1509, 70836, 77196, 83821, 90711, 97866, 105286, 112971, 120921, 129136,
    135312, 144057, 153067, 162342, 171882, 181687, 191757, 199788, 210388, 221253, 232383, 243778, 255438,
    265059, 277249, 289704, 302424, 315409, 263123, 339870, 353650, 367695, 382005, 394276, 409116, 424221,
    439591, 455226, 468822, 484987, 501417, 518112, 532768, 549993, 567483, 585238, 600954, 619239, 637789,
    591068, 673380, 692725, 712335
};
#define SWING_SPEEDS ((int)(sizeof swing_speeds / sizeof *swing_speeds))

/* radius * -sin(angle), 256 to a turn: screen coordinates grow downward. Even, rounded down as the original's. */
static int sine(int angle, int radius)
{
    int k = (256 - angle) & 0xFF, half = k & 0x7F;
    int product = (short)sines[half > 64 ? 128 - half : half] * (short)radius;
    return k > 128 ? -((product + 255) >> 8) * 2 : (product >> 8) * 2;
}

static int cosine(int angle, int radius) { return sine(angle - 64, radius); }

static int absolute(int v) { return v < 0 ? -v : v; }

/* Angle of (dx, dy) in 256ths of a turn, counterclockwise from the right; straight lines between octants. */
static int angle_of(int dx, int dy)
{
    int x = absolute(dx), y = absolute(dy), angle;
    if (!x && !y) return 0;
    angle = x >= y ? y * 32 / x : 64 - x * 32 / y;
    if (dx < 0) angle = 128 - angle;
    return (dy > 0 ? -angle : angle) & 0xFF;
}

static int centre_x(const MmBody *b) { return mm_pixel(b->x) + (b->hitbox.left + b->hitbox.right) / 2; }
static int centre_y(const MmBody *b) { return mm_pixel(b->y) + (b->hitbox.top + b->hitbox.bottom) / 2; }
static int middle_x(const MmEnemy *e) { return mm_pixel(e->x) + (e->hitbox.left + e->hitbox.right) / 2; }
static int middle_y(const MmEnemy *e) { return mm_pixel(e->y) + (e->hitbox.top + e->hitbox.bottom) / 2; }

/* A new state starts its animation over. */
static void change(MmEnemy *e, int state)
{
    e->state = (short)state;
    e->timer = 0;
    e->age = -1;
}

/* Steps of the circle a waiting Mellow flies: cosine and sine of its 16 angles, with a radius of 256. */
static const short orbit[16][2] = {
    {0, -254}, {96, -236}, {180, -180}, {236, -96}, {254, 0}, {236, 96}, {180, 180}, {96, 236},
    {0, 254}, {-96, 236}, {-180, 180}, {-236, 96}, {-254, 0}, {-236, -96}, {-180, -180}, {-96, -236}
};

/* angle: e->angle steps 32 of 512 a tick, half of it being the direction, clockwise from up. */
static void mellow(const MmWorld *w, const MmBody *player, MmEnemy *e)
{
    int distance = centre_x(player) - middle_x(e);
    (void)w;
    if (e->state == MM_MELLOW_DIVE || e->state == MM_MELLOW_BACK) {
        e->x += e->vx; e->y += e->vy;
        if (e->state == MM_MELLOW_DIVE) {
            ++e->timer;
            if (e->vy >= 0 ? middle_y(e) >= e->land_y : middle_y(e) < e->land_y) { e->vy = -e->vy; e->state = MM_MELLOW_BACK; }
        } else if (--e->timer < 0) { e->state = MM_MELLOW_CCW; e->timer = MM_MELLOW_PAUSE_TICKS; }
        return;
    }
    if (e->timer) --e->timer;
    else if (distance > -MM_MELLOW_SIGHT && distance < MM_MELLOW_SIGHT) {
        int angle = angle_of(distance, centre_y(player) - middle_y(e));
        e->vx = cosine(angle, 512); e->vy = sine(angle, 1024);
        e->land_y = (short)centre_y(player);
        e->state = MM_MELLOW_DIVE;
        return;
    }
    e->x += orbit[e->angle >> 5][0];
    e->y += orbit[e->angle >> 5][1];
    e->angle = (e->angle + (e->state == MM_MELLOW_CCW ? 32 : -32)) & 0x1FF;
    if (!e->angle) e->state = e->state == MM_MELLOW_CCW ? MM_MELLOW_CW : MM_MELLOW_CCW;
}

static void rio(const MmWorld *w, const MmBody *player, MmEnemy *e)
{
    int distance = centre_x(player) - middle_x(e);
    switch (e->state) {
    case MM_RIO_WAIT:
        if (distance <= -MM_RIO_SIGHT || distance >= MM_RIO_SIGHT) return;
        e->vy = MM_RIO_DIVE_VY;
        e->vx = distance < 0 ? -MM_RIO_VX : MM_RIO_VX;
        change(e, MM_RIO_SWOOP);
        return;
    case MM_RIO_SWOOP:
        if (slide(w, e, e->vx, 0)) { e->vx = -e->vx; e->vy = -e->vy; e->state = MM_RIO_RISE; return; }
        if (e->vy && slide(w, e, 0, e->vy)) { e->vy = -e->vy; e->state = MM_RIO_RISE; return; }
        e->vy -= MM_RIO_BRAKE;
        if (e->vy < 0) { e->turns = (short)e->vx; e->vx = e->vy = 0; e->state = MM_RIO_HOVER; }
        return;
    case MM_RIO_HOVER:
        if (middle_y(e) >= centre_y(player)) { e->vx = e->turns; e->vy = -1; e->state = MM_RIO_RISE; }
        else {
            int angle = angle_of(distance, centre_y(player) - middle_y(e));
            slide(w, e, cosine(angle, 256), 0);
            slide(w, e, 0, sine(angle, 256));
        }
        return;
    case MM_RIO_RISE:
        if (slide(w, e, e->vx, 0)) e->vx = -e->vx;
        if (slide(w, e, 0, e->vy)) change(e, MM_RIO_LAND);
        else e->vy -= MM_RIO_BRAKE;
        return;
    default:
        if (++e->timer >= MM_RIO_LAND_TICKS) change(e, MM_RIO_WAIT);
    }
}

/* Lands on its feet and picks: acid if Samus is close, another hop if not. */
static void kihunter_decide(const MmBody *player, MmEnemy *e, int random)
{
    int distance = centre_x(player) - middle_x(e);
    e->facing_left = distance < 0;
    if (distance > -MM_KIHUNTER_SIGHT && distance < MM_KIHUNTER_SIGHT) change(e, MM_KIHUNTER_SPIT);
    else {
        e->vy = -(8 - (random & 1)) * MM_UNIT;
        e->vx = distance < 0 ? -2 * MM_UNIT : 2 * MM_UNIT;
        change(e, MM_KIHUNTER_CROUCH);
    }
}

/* The wings come off where it is; it falls. home holds them from here on. */
static void kihunter_shed(MmEnemy *e)
{
    e->holding = 1;
    e->rest = 1;
    e->home_x = e->x;
    e->home_y = e->y;
    e->vy = MM_UNIT;
    change(e, MM_KIHUNTER_FALL);
}

/* The loose wings fall like a leaf: down and across on an arc of 48 px, slowing down, then the other way.
   Pixels from the start of each arc, from the original's sines and speeds. */
static void loose_wings(const MmWorld *w, MmEnemy *e)
{
    static const signed char arcs[2][MM_WINGS_ARC_TICKS + 1][2] = {
        {{0, 0}, {-3, 3}, {-6, 6}, {-9, 8}, {-12, 9}, {-15, 11}, {-17, 12}, {-20, 12}, {-22, 13}, {-24, 14},
         {-27, 14}, {-28, 14}, {-29, 14}, {-31, 14}, {-31, 14}, {-32, 14}, {-32, 14}, {-33, 14}, {-34, 14}},
        {{0, 0}, {2, 3}, {5, 5}, {8, 7}, {11, 9}, {14, 10}, {16, 11}, {18, 12}, {21, 13}, {23, 13},
         {25, 14}, {27, 14}, {28, 14}, {30, 14}, {30, 14}, {31, 14}, {31, 14}, {32, 14}, {33, 14}}
    };
    const signed char (*arc)[2] = arcs[e->rest > MM_WINGS_ARC_TICKS];
    int k = (e->rest - 1) % MM_WINGS_ARC_TICKS;
    e->home_y += (arc[k + 1][1] - arc[k][1]) * MM_UNIT;
    if (e->rest > MM_WINGS_ARC_TICKS) { /* Only this arc looks for the floor, as in the original. */
        int x = mm_pixel(e->home_x) + 8, y = mm_pixel(e->home_y) + 18; /* The centre. */
        MmRect r;
        r.left = x - 10; r.right = x + 10; r.top = y; r.bottom = y + 10;
        if (mm_rect_blocked(w, r)) { e->rest = 0; return; }
    }
    e->home_x += (arc[k + 1][0] - arc[k][0]) * MM_UNIT;
    if (++e->rest > 2 * MM_WINGS_ARC_TICKS) e->rest = 1;
}

/* swing: angle of the swoop, 8.8 of 256 a turn; aim and land_y: its centre; length and step: its radii. */
static void kihunter(const MmWorld *w, const MmBody *player, MmEnemy *e)
{
    int distance = centre_x(player) - middle_x(e);
    switch (e->state) {
    case MM_KIHUNTER_FLY: {
        int below = centre_y(player) - middle_y(e);
        if (slide(w, e, 0, e->vy)) e->vy = -e->vy;
        else if (e->y < e->home_y - MM_KIHUNTER_RANGE * MM_UNIT) e->vy = MM_UNIT;
        else if (e->y >= e->home_y + MM_KIHUNTER_RANGE * MM_UNIT) e->vy = -MM_UNIT;
        if (slide(w, e, e->vx, 0)) { e->vx = -e->vx; e->facing_left = e->vx < 0; }
        if (distance <= -MM_KIHUNTER_SIGHT || distance >= MM_KIHUNTER_SIGHT || below < 32) return;
        e->facing_left = distance < 0;
        e->vx = distance < 0 ? -MM_UNIT : MM_UNIT;
        e->swing = distance < 0 ? 255 << 8 : 128 << 8;
        e->aim = (short)centre_x(player);
        e->land_y = (short)middle_y(e);
        e->length = (short)(distance < 0 ? -distance : distance);
        e->step = (short)below;
        e->turns = 0; /* The speed of the angle. */
        change(e, MM_KIHUNTER_SWOOP);
        return;
    }
    case MM_KIHUNTER_SWOOP: {
        int left = e->facing_left, angle;
        if (e->turns < MM_KIHUNTER_SWOOP_SPEED) e->turns += MM_KIHUNTER_SWOOP_ACCEL;
        e->swing += left ? -e->turns : e->turns;
        if (left ? e->swing < 128 << 8 : e->swing >= 256 << 8) { e->vy = MM_UNIT; change(e, MM_KIHUNTER_FLY); return; }
        angle = e->swing >> 8;
        if (slide(w, e, (e->aim + cosine(angle, e->length) - middle_x(e)) * MM_UNIT, 0) ||
            slide(w, e, 0, (e->land_y + sine(angle, e->step) - middle_y(e)) * MM_UNIT)) {
            e->vx = -e->vx; e->facing_left = e->vx < 0; e->vy = -MM_UNIT;
            change(e, MM_KIHUNTER_CLIMB);
        }
        return;
    }
    case MM_KIHUNTER_CLIMB:
        if (slide(w, e, e->vx, 0) || slide(w, e, 0, e->vy) || e->y < e->home_y) { e->vy = MM_UNIT; change(e, MM_KIHUNTER_FLY); }
        return;
    case MM_KIHUNTER_FALL:
        if (slide(w, e, 0, e->vy)) kihunter_decide(player, e, 0);
        else e->vy += MM_KIHUNTER_FALL_GRAVITY;
        return;
    case MM_KIHUNTER_CROUCH:
        if (++e->timer >= MM_KIHUNTER_CROUCH_TICKS) change(e, MM_KIHUNTER_HOP);
        return;
    case MM_KIHUNTER_HOP:
        if (slide(w, e, 0, e->vy)) {
            if (e->vy < 0) e->vy = MM_UNIT;
            else change(e, MM_KIHUNTER_LAND);
            return;
        }
        if (slide(w, e, e->vx, 0)) { e->vx = -e->vx; e->facing_left = e->vx < 0; }
        e->vy += MM_KIHUNTER_FALL_GRAVITY;
        return;
    case MM_KIHUNTER_LAND:
        if (++e->timer >= MM_KIHUNTER_LAND_TICKS) kihunter_decide(player, e, mm_pixel(e->x));
        return;
    default:
        if (++e->timer == MM_KIHUNTER_SPIT_AT) e->spit = 1;
        else if (e->timer >= MM_KIHUNTER_SPIT_TICKS) kihunter_decide(player, e, mm_pixel(e->x));
    }
}

/* The segments and the head on their arc: each one is a quarter further along the swing than the one before. */
static void maw_pose(MmEnemy *e)
{
    int k, quarter = (e->swing >> 16) >> 2, turn = e->aim >= 128 ? quarter : -quarter;
    int origin_x = cosine(128, e->length), origin_y = sine(128, e->length >> 1);
    for (k = 1; k <= MM_MAW_SEGMENTS; ++k) {
        int angle = 128 + k * turn, x = cosine(angle, e->length) - origin_x, y = sine(angle, e->length >> 1) - origin_y;
        y += sine(e->aim, x);
        x += cosine(e->aim, x) - cosine(0, x);
        if (k < MM_MAW_SEGMENTS) { e->joints[k][0] = (signed char)x; e->joints[k][1] = (signed char)y; }
        else { e->x = e->home_x + x * MM_UNIT; e->y = e->home_y + y * MM_UNIT; }
    }
}

static void maw(const MmWorld *w, const MmBody *player, MmEnemy *e)
{
    int dx, dy, distance;
    (void)w;
    if (e->rest >= 0) --e->rest;
    if (e->state == MM_MAW_WAIT) {
        dx = mm_pixel(player->x) + (player->hitbox.left + player->hitbox.right) / 2 - mm_pixel(e->x) - 16;
        dy = mm_pixel(player->y) + (player->hitbox.top + player->hitbox.bottom) / 2 - mm_pixel(e->y) - 16;
        if (absolute(dx) >= MM_MAW_SIGHT || absolute(dy) >= MM_MAW_SIGHT) return;
        e->aim = (short)angle_of(dx, dy);
        distance = cosine(e->aim, absolute(dx)) * (dx < 0 ? -1 : 1) + sine(e->aim, absolute(dy)) * (dy < 0 ? -1 : 1);
        if (distance < MM_MAW_BLIND) { e->rest = MM_MAW_REST_TICKS; return; }
        if (distance >= MM_MAW_SIGHT) return;
        e->length = (short)((distance < MM_MAW_REACH ? distance : MM_MAW_REACH) >> 1);
        e->back = ((64 - e->aim + 16) & 0xFF) >> 5;
        e->swing = e->step = 0;
        e->age = -1;
        e->state = MM_MAW_ATTACK;
    } else if (e->state == MM_MAW_ATTACK) {
        maw_pose(e);
        /* The table goes out with its first half and back with the second, from where it is. */
        e->swing += e->turns ? -swing_speeds[e->step] : swing_speeds[e->step];
        if (e->step < SWING_SPEEDS - 1) ++e->step;
        if (e->swing < 0) {
            e->state = MM_MAW_COOL;
            e->rest = MM_MAW_REST_TICKS;
            e->timer = MM_MAW_COOL_TICKS;
            e->turns = 0;
            /* From the side it turns home in two steps. */
            e->back = e->back == 2 ? (e->facing_left ? 1 : 3) : e->back == 6 ? (e->facing_left ? 7 : 5) : e->facing_left ? 0 : 4;
            e->age = 7;
        } else if (e->swing >= 128 << 16) { e->swing = 128 << 16; e->turns = 1; }
    } else {
        if ((e->back & 1) && e->timer <= MM_MAW_COOL_TICKS - 4) { e->back = e->facing_left ? 0 : 4; e->age = 7; }
        if (--e->timer <= 0) { e->state = MM_MAW_WAIT; e->holding = 0; e->rest = MM_MAW_REST_TICKS; }
    }
}

int mm_maw_hold(const MmWorld *w, MmBody *player, MmEnemyPool *pool)
{
    static const signed char grip[8][2] = {{0, -16}, {8, -8}, {16, 0}, {8, 8}, {0, 16}, {-8, 8}, {-16, 0}, {-8, -8}};
    int i, held = 0;
    if (!pool->maws) return 0;
    for (i = 0; i < pool->count && !held; ++i) {
        MmEnemy *e = &pool->enemies[i];
        MmRect r, body;
        if (e->kind != MM_ENEMY_MAW || !e->active || e->frozen || !e->awake) continue;
        if (!e->holding) {
            if (e->rest >= 0 || e->state == MM_MAW_WAIT) continue;
            r = mm_enemy_rect(e);
            body.left = mm_pixel(player->x) + player->hitbox.left; body.right = mm_pixel(player->x) + player->hitbox.right;
            body.top = mm_pixel(player->y) + player->hitbox.top; body.bottom = mm_pixel(player->y) + player->hitbox.bottom;
            if (r.left >= body.right || r.right <= body.left || r.top >= body.bottom || r.bottom <= body.top) continue;
            e->holding = 1;
        }
        held = 1;
        player->spin_jumping = 0;
        player->vx = e->x + (16 + grip[e->back][0] - (player->hitbox.left + player->hitbox.right) / 2) * MM_UNIT - player->x;
        player->vy = e->y + (16 + grip[e->back][1] - (player->hitbox.top + player->hitbox.bottom) / 2) * MM_UNIT - player->y;
        mm_move(w, player);
        player->vx = player->vy = player->speed = player->run_extra = 0;
    }
    return held;
}

/* The original header gives radii, so its 8x12 Skree is 16x24 pixels. */
/* B3:8890. The pipe launches one Zebbo at a time. Direction is fixed at launch. */
static void zebbo(const MmWorld *w, const MmBody *player, MmEnemy *e)
{
    int y = mm_pixel(player->y) + (player->hitbox.top + player->hitbox.bottom) / 2;
    (void)w;
    if (e->state == MM_ENEMY_STATE_IDLE) {
        int dx = mm_pixel(player->x) + 20 - mm_pixel(e->home_x) - 8;
        int dy = y - mm_pixel(e->home_y) - 8;
        if (e->timer) { --e->timer; e->awake = 0; return; }
        if (dy >= 0 || dy < -96 || absolute(dx) >= 64) { e->awake = 0; return; }
        e->facing_left = dx < 0;
        e->state = MM_ENEMY_STATE_PREPARE;
        e->age = -1;
    } else if (e->state == MM_ENEMY_STATE_PREPARE) {
        e->y -= MM_UNIT;
        if (e->y <= e->home_y - 16 * MM_UNIT && mm_pixel(e->y) + 8 < y) {
            e->state = MM_ENEMY_STATE_ATTACK;
            e->age = -1;
        }
    } else e->x += e->facing_left ? -2 * MM_UNIT : 2 * MM_UNIT;
}

const MmEnemyDef mm_enemy_defs[MM_ENEMY_KIND_COUNT] = {
    {walker, 10, 10, {0, 0, 16, 16}, MM_ENEMY_WALK_SPEED},
    {crawler, 15, 5, {0, 0, 16, 16}, MM_CRAWL_SPEED},
    {skree, 15, 10, {0, 0, 16, 24}, 0},
    {ripper, 200, 5, {0, 0, 16, 8}, MM_RIPPER_SPEED},
    {alcoon, 200, 50, {0, 0, 16, 48}, 0},
    {waver, 30, 10, {0, 0, 16, 16}, MM_WAVER_SPEED},
    {maw, 1600, 0, {0, 0, 32, 32}, 0},
    {mellow, 9, 8, {0, 0, 16, 8}, 0},
    {rio, 45, 15, {0, 0, 32, 14}, 0},
    {crawler, 200, 120, {0, 0, 16, 16}, MM_CRAWL_SPEED},
    {kihunter, 60, 20, {0, 0, 16, 36}, 0},
    {zebbo, 30, 20, {0, 0, 16, 16}, 0}
};

void mm_enemy_pool_init(MmEnemyPool *pool)
{
    int i;
    pool->count = 0;
    pool->flying = pool->maws = pool->events = pool->awake_count = 0;
    pool->random = 0x61;
    for (i = 0; i < MM_FIREBALL_MAX; ++i) pool->fireballs[i].active = 0;
}

int mm_enemy_spawn(MmEnemyPool *pool, int kind, int x, int y, int param)
{
    MmEnemy *e;
    const MmEnemyDef *def;
    int i;
    if (pool->count >= MM_ENEMY_MAX || kind < 0 || kind >= MM_ENEMY_KIND_COUNT) return -1;
    def = &mm_enemy_defs[kind];
    e = &pool->enemies[pool->count];
    e->x = x * MM_UNIT;
    e->y = y * MM_UNIT;
    e->vx = e->vy = 0;
    e->hitbox = def->hitbox;
    e->kind = kind;
    e->health = def->health;
    e->damage = def->damage;
    e->grounded = 0;
    e->facing_left = (kind == MM_ENEMY_RIPPER || kind == MM_ENEMY_WAVER) && !param;
    e->state = e->timer = e->turns = e->angle = e->flat = e->gap = 0;
    e->back = param & 3;
    e->home_x = e->x;
    e->home_y = e->y;
    e->land_y = -1;
    e->spit = 0;
    e->swing = e->length = e->aim = e->step = e->holding = e->rest = 0;
    for (i = 0; i < MM_MAW_SEGMENTS; ++i) e->joints[i][0] = e->joints[i][1] = 0;
    if (kind == MM_ENEMY_KIHUNTER) { e->vx = -MM_UNIT; e->vy = MM_UNIT; e->facing_left = 1; }
    if (kind == MM_ENEMY_MAW) { /* On the floor, facing up, or on the ceiling. */
        e->facing_left = param != 0;
        e->back = param ? 0 : 4;
        ++pool->maws;
    }
    if (def->behavior == crawler) {
        e->vx = (param >> 2 & 3) == 0 ? -def->speed : def->speed;
        e->vy = (param >> 2 & 3) == 2 ? -def->speed : def->speed;
    }
    e->age = e->frame = 0;
    e->active = 1;
    e->frozen = e->awake = e->far = e->sink = 0;
    return pool->count++;
}

void mm_enemy_tick(const MmWorld *w, const MmBody *player, MmEnemyPool *pool, const MmRect *view)
{
    MmWorld near = *w;
    int i, before, left = 0, top = 0, right = 0, bottom = 0, jumped = 1;
    MmEnemy *e;
    if (view) {
        const MmRect *s = w->solids;
        left = view->left * MM_UNIT; top = view->top * MM_UNIT;
        right = view->right * MM_UNIT; bottom = view->bottom * MM_UNIT;
        /* Doors out of the picture cannot stop anyone here. */
        for (i = w->solid_count; i > 0; --i, ++s)
            if (s->left < view->right + 32 && s->right > view->left - 32 &&
                s->top < view->bottom + 32 && s->bottom > view->top - 32) break;
        if (i <= 0) near.solid_count = 0;
        {
            short x = view->left, y = view->top, dx = x - pool->view_x, dy = y - pool->view_y;
            jumped = dx < -MM_VIEW_STEP || dx > MM_VIEW_STEP || dy < -MM_VIEW_STEP || dy > MM_VIEW_STEP;
            pool->view_x = x; pool->view_y = y;
        }
    }
    pool->random = (pool->random * 5 + 0x11) & 0xFFFF; /* The original's generator. */
    pool->events = 0;
    fireballs(w, pool, view);
    ++pool->turn;
    pool->awake_count = 0;
    for (i = 0, e = pool->enemies; i < pool->count; ++i, ++e) {
        if (e->far) {
            if (!jumped && ((i + pool->turn) & 3)) continue;
            e->far = 0;
        }
        e->awake = 0;
        if (!e->active) {
            if (e->kind == MM_ENEMY_ZEBBO && e->timer > 0 && !--e->timer) {
                e->active = 1;
                e->health = mm_enemy_defs[e->kind].health;
                e->x = e->home_x; e->y = e->home_y;
                e->age = 0; e->state = MM_ENEMY_STATE_IDLE;
            }
            continue;
        }
        e->awake = !view || e->state != MM_ENEMY_STATE_IDLE ||
            (e->x < right && e->y < bottom && e->x + e->hitbox.right * MM_UNIT > left &&
             e->y + e->hitbox.bottom * MM_UNIT > top);
        if (e->awake) pool->awake[pool->awake_count++] = e;
        if (e->kind == MM_ENEMY_KIHUNTER && e->rest) loose_wings(&near, e);
        if (e->frozen) { --e->frozen; continue; }
        if (!e->awake) {
            const int margin = MM_ENEMY_FAR * MM_UNIT;
            e->far = !(e->kind == MM_ENEMY_KIHUNTER && e->rest) &&
                (e->x >= right + margin || e->y >= bottom + margin || e->x + e->hitbox.right * MM_UNIT <= left - margin ||
                 e->y + e->hitbox.bottom * MM_UNIT <= top - margin);
            continue;
        }
        before = e->state;
        mm_enemy_defs[e->kind].behavior(&near, player, e);
        if (e->kind == MM_ENEMY_ZEBBO && view && e->state == MM_ENEMY_STATE_ATTACK &&
            (e->x + 16 * MM_UNIT <= left || e->x >= right)) {
            e->x = e->home_x; e->y = e->home_y;
            e->timer = 48; e->state = MM_ENEMY_STATE_IDLE; e->awake = 0;
        }
        if (e->kind == MM_ENEMY_SKREE) {
            if (e->state != before) pool->events |= e->state == MM_ENEMY_STATE_ATTACK ? MM_ENEMY_DIVED :
                                                    e->state == MM_ENEMY_STATE_BURROW ? MM_ENEMY_BURROWED : 0;
            else if (e->state == MM_ENEMY_STATE_BURROW && e->timer == MM_SKREE_CHIPS_AT) mm_skree_chips(pool, e);
        } else if (e->kind == MM_ENEMY_ALCOON) {
            if (before == MM_ALCOON_WAIT && e->state == MM_ALCOON_RISE) pool->events |= MM_ENEMY_ROSE;
            if (e->turns < 0) e->turns = pool->random & 3 ? (int)(pool->random & 3) : 2;
            if (e->spit) { spit(pool, e); e->spit = 0; pool->events |= MM_ENEMY_SPAT; }
        } else if (e->kind == MM_ENEMY_RIO) {
            if (before == MM_RIO_WAIT && e->state == MM_RIO_SWOOP) pool->events |= MM_ENEMY_SWOOPED;
        } else if (e->kind == MM_ENEMY_KIHUNTER && e->spit) {
            int side = e->facing_left ? -1 : 1;
            throw_one(pool, e, MM_THROWN_ACID, side * 22, -16, side * MM_ACID_SPEED, 0);
            e->spit = 0;
            pool->events |= MM_ENEMY_ACID;
        }
        ++e->age; /* A state change set it to -1, so its animation starts at 0. */
        if (e->kind == MM_ENEMY_MAW) {
            if (e->age >= MM_MAW_LOOP_TICKS) e->age = 0;
            if (e->age == MM_MAW_BITE_AGE) pool->events |= MM_ENEMY_BIT;
        }
    }
}

MmRect mm_fireball_rect(const MmFireball *f)
{
    int x = mm_pixel(f->x), y = mm_pixel(f->y), radius = f->kind == MM_THROWN_CHIP ? MM_CHIP_RADIUS : MM_FIREBALL_RADIUS;
    int tall = radius;
    MmRect r;
    if (f->kind >= MM_THROWN_ACID) { radius = 2; tall = 8; } /* A drip, taller than wide. */
    r.left = x - radius; r.right = x + radius;
    r.top = y - tall; r.bottom = y + tall;
    return r;
}

MmRect mm_enemy_rect(const MmEnemy *e)
{
    MmRect r;
    r.left = mm_pixel(e->x) + e->hitbox.left;
    r.top = mm_pixel(e->y) + e->hitbox.top + e->sink;
    r.right = mm_pixel(e->x) + e->hitbox.right;
    r.bottom = mm_pixel(e->y) + e->hitbox.bottom + e->sink;
    return r;
}

int mm_enemy_damage(const MmEnemy *e, int shot, int damage)
{
    if (e->kind == MM_ENEMY_KIHUNTER) return shot == MM_SHOT_BEAM ? damage >> 1 : shot == MM_SHOT_BOMB ? 0 : damage << 1;
    if (e->kind == MM_ENEMY_SCISER && shot == MM_SHOT_BOMB) return damage << 1;
    return damage;
}

int mm_enemy_hurt(MmEnemy *e, int damage, int ice)
{
    if (ice && !e->frozen) {
        e->frozen = MM_FREEZE_TICKS;
        if (e->kind == MM_ENEMY_MAW) e->holding = 0;
        if (damage >= e->health) return 0;
    }
    e->health -= damage;
    if (e->health > 0) {
        if (e->kind == MM_ENEMY_KIHUNTER && e->health <= MM_KIHUNTER_WINGLESS && !e->holding) kihunter_shed(e);
        return 0;
    }
    e->active = e->frozen = 0;
    if (e->kind == MM_ENEMY_ZEBBO) e->timer = 0;
    return 1;
}

void mm_zebbo_respawn(MmEnemy *e)
{
    e->timer = MM_ZEBBO_RESPAWN;
}
