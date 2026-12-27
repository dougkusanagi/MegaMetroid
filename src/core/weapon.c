#include "core/weapon.h"

static int beam_blocked(const MmWorld *w, int x, int y)
{
    MmRect bounds = {x - MM_BEAM_RADIUS, y - MM_BEAM_RADIUS,
                     x + MM_BEAM_RADIUS, y + MM_BEAM_RADIUS};
    return mm_rect_blocked(w, bounds);
}

static void impact(MmBeam *b, int x, int y)
{
    b->active = 0;
    b->impact_ticks = MM_IMPACT_TICKS;
    b->impact_x = x; b->impact_y = y;
}

/* Original projectile acceleration happens before the movement of the same tick. Missiles
   add the generic $0010 to their table ($0040 cardinal, $0036 diagonal); supers use their
   own $0100/$00B6 table. Beams keep $0010. */
static void accelerate(MmBeam *b)
{
    int diagonal = b->vx && b->vy, accel;
    switch (b->kind) {
    case MM_SHOT_MISSILE: accel = diagonal ? MM_MISSILE_DIAGONAL_ACCEL : MM_MISSILE_ACCEL; break;
    case MM_SHOT_SUPER: accel = diagonal ? MM_SUPER_DIAGONAL_ACCEL : MM_SUPER_ACCEL; break;
    default: accel = MM_BEAM_ACCEL; break;
    }
    if (b->vx) b->vx += b->vx > 0 ? accel : -accel;
    if (b->vy) b->vy += b->vy > 0 ? accel : -accel;
}

static void advance(MmBeam *b, const MmWorld *w, MmCamera camera)
{
    int x = mm_pixel(b->x), y = mm_pixel(b->y);
    int nx, ny;
    /* The original accelerates before moving, including the spawn tick. */
    accelerate(b);
    ++b->age;
    nx = mm_pixel(b->x + b->vx); ny = mm_pixel(b->y + b->vy);
    /* Sweep every crossed pixel so the beam cannot skip a thin wall. A blocked rectangle stays
       blocked when it grows, so if the box around the whole path is free, no step on it is blocked
       and the per-pixel sweep (about 3 scanlines a pixel) is skipped. */
    if (b->beam & MM_BEAM_WAVE) { x = nx; y = ny; } /* Flies through walls. */
    if (x != nx || y != ny) {
        /* In a straight line it starts at the first step: the box is then the path itself. */
        short from_x = y == ny ? x + (x < nx ? 1 : -1) : x, from_y = x == nx ? y + (y < ny ? 1 : -1) : y;
        MmRect path = {(x < nx ? from_x : nx) - MM_BEAM_RADIUS, (y < ny ? from_y : ny) - MM_BEAM_RADIUS,
                       (x > nx ? from_x : nx) + MM_BEAM_RADIUS, (y > ny ? from_y : ny) + MM_BEAM_RADIUS};
        if (!mm_rect_blocked(w, path)) { x = nx; y = ny; }
        else if (x == nx || y == ny) { /* Halve it to find the hit. */
            short from = 0, to = x == nx ? ny - y : nx - x, sign = to < 0 ? -1 : 1;
            to *= sign;
            while (to - from > 1) {
                short half = (short)(from + to) >> 1, near = half * sign;
                MmRect part = path;
                if (y == ny) { if (sign > 0) part.right = x + near + MM_BEAM_RADIUS; else part.left = x + near - MM_BEAM_RADIUS; }
                else if (sign > 0) part.bottom = y + near + MM_BEAM_RADIUS;
                else part.top = y + near - MM_BEAM_RADIUS;
                if (mm_rect_blocked(w, part)) to = half; else from = half;
            }
            if (y == ny) x += to * sign; else y += to * sign;
            impact(b, x, y);
            return;
        }
    }
    while (x != nx || y != ny) {
        if (x != nx) x += x < nx ? 1 : -1;
        if (y != ny) y += y < ny ? 1 : -1;
        if (beam_blocked(w, x, y)) { impact(b, x, y); return; }
    }
    b->x += b->vx; b->y += b->vy;
    /* Missiles have no timer: like the original, they go until a wall or off screen. */
    if (b->life && --b->life <= 0) { b->active = 0; return; }
    if (x < camera.x - 8 || x >= camera.x + 264 ||
        y < camera.y - 8 || y >= camera.y + 232) b->active = 0;
}

void mm_beam_point(const MmBeam *b, int *x, int *y)
{
    static const signed char swing[MM_WAVE_TICKS] = {0, 5, 9, 11, 12, 11, 9, 5, 0, -5, -9, -11, -12, -11, -9, -5};
    int off;
    *x = mm_pixel(b->x); *y = mm_pixel(b->y);
    if (!(b->beam & MM_BEAM_WAVE)) return;
    off = swing[b->age & (MM_WAVE_TICKS - 1)];
    if (!b->vy) *y += off;
    else if (!b->vx) *x += off;
    else {
        off -= off >> 2; /* About off / sqrt(2) on each axis. */
        *x += off;
        *y += (b->vx < 0) == (b->vy < 0) ? -off : off;
    }
}

static int beam_damage(int beam)
{
    int damage = beam & MM_BEAM_WAVE ? beam & MM_BEAM_ICE ? 60 : 50 : beam & MM_BEAM_ICE ? 30 : MM_BEAM_DAMAGE;
    return beam & MM_BEAM_CHARGED ? damage * MM_CHARGED_FACTOR : damage;
}

static MmBeam *free_beam(MmWeapon *w)
{
    int i;
    for (i = 0; i < MM_BEAM_COUNT; ++i)
        if (!w->beams[i].active && !w->beams[i].impact_ticks) return &w->beams[i];
    return 0;
}

static int shot_on_screen(const MmWeapon *w)
{
    int i;
    for (i = 0; i < MM_BEAM_COUNT; ++i)
        if (w->beams[i].active || w->beams[i].impact_ticks) return 1;
    return 0;
}

static int ammo_for(const MmWeapon *w, int weapon)
{
    return weapon == MM_WEAPON_MISSILE ? w->missiles :
           weapon == MM_WEAPON_SUPER ? w->supers : 1;
}

/* The palette changes with the shot on screen, so a change waits until it is gone. */
static void apply_cycle(MmWeapon *w)
{
    int next, i;
    if (!w->cycle_pending || shot_on_screen(w)) return;
    w->cycle_pending = 0;
    next = w->selected;
    for (i = 0; i < MM_WEAPON_COUNT; ++i) {
        next = (next + 1) % MM_WEAPON_COUNT;
        if (ammo_for(w, next)) break;
    }
    w->selected = next;
}

/* The cannon trace in `steps` equal steps from (bx, by) to (bx + ex, by + ey), where steps is the
   larger of |ex| and |ey|. Step k tests the beam at bx + ex * k / steps (rounded toward zero), and
   likewise for y. Each coordinate is kept as quotient and remainder, so no step needs a software
   32-bit multiply or divide on the 68000 (about 8 scanlines each). A blocked rectangle stays
   blocked when it grows, so a trace whose whole box is free has no blocked step; and body, where Samus is, is free. */
#define TRACE_RUN 6
static int cannon_trace(const MmWorld *w, MmRect body, int bx, int by, int ex, int ey, int steps, int *hit_x, int *hit_y)
{
    short ax = ex < 0 ? -ex : ex, ay = ey < 0 ? -ey : ey;
    short qx = 0, qy = 0, rx = 0, ry = 0, step;
    MmRect box = {(ex < 0 ? bx + ex : bx) - MM_BEAM_RADIUS, (ey < 0 ? by + ey : by) - MM_BEAM_RADIUS,
                  (ex < 0 ? bx : bx + ex) + MM_BEAM_RADIUS, (ey < 0 ? by : by + ey) + MM_BEAM_RADIUS};
    if (!mm_rect_blocked(w, box)) return 0;
    /* TRACE_RUN steps at a time: a box around a free run has none of them blocked. */
    for (step = 0; step < steps; step += TRACE_RUN) {
        short n = steps - step < TRACE_RUN ? steps - step : TRACE_RUN, k;
        short to_qx = qx, to_qy = qy, to_rx = rx, to_ry = ry, x = bx + (ex < 0 ? -qx : qx), y = by + (ey < 0 ? -qy : qy), to_x, to_y;
        for (k = n; k > 0; --k) {
            to_rx += ax; if (to_rx >= steps) { to_rx -= steps; ++to_qx; }
            to_ry += ay; if (to_ry >= steps) { to_ry -= steps; ++to_qy; }
        }
        to_x = bx + (ex < 0 ? -to_qx : to_qx); to_y = by + (ey < 0 ? -to_qy : to_qy);
        box = (MmRect){(x < to_x ? x : to_x) - MM_BEAM_RADIUS, (y < to_y ? y : to_y) - MM_BEAM_RADIUS,
                       (x > to_x ? x : to_x) + MM_BEAM_RADIUS, (y > to_y ? y : to_y) + MM_BEAM_RADIUS};
        if ((box.left < body.left || box.right > body.right || box.top < body.top || box.bottom > body.bottom) &&
            mm_rect_blocked(w, box)) for (k = n; k > 0; --k) {
            rx += ax; if (rx >= steps) { rx -= steps; ++qx; }
            ry += ay; if (ry >= steps) { ry -= steps; ++qy; }
            x = bx + (ex < 0 ? -qx : qx);
            y = by + (ey < 0 ? -qy : qy);
            if (beam_blocked(w, x, y)) { *hit_x = x; *hit_y = y; return 1; }
        }
        qx = to_qx; qy = to_qy; rx = to_rx; ry = to_ry;
    }
    return 0;
}

void mm_weapon_init(MmWeapon *w)
{
    w->selected = MM_WEAPON_BEAM;
    w->missiles = MM_START_MISSILES;
    w->supers = MM_START_SUPERS;
    w->missiles_max = MM_START_MISSILES;
    w->supers_max = MM_START_SUPERS;
    w->upgrades = 0;
    mm_weapon_clear_shots(w);
}

void mm_weapon_clear_shots(MmWeapon *w)
{
    int i;
    w->cooldown = w->repeating = w->fired = w->cycle_pending = 0;
    w->fired_kind = -1;
    w->charge = w->fired_beam = 0;
    for (i = 0; i < MM_BEAM_COUNT; ++i) {
        MmBeam empty = {0};
        w->beams[i] = empty;
    }
}

void mm_weapon_cycle(MmWeapon *w)
{
    w->cycle_pending = 1;
}

/* The body centre the cannon is traced from, in pixels from the body position. */
#define CANNON_BASE_X 20
#define CANNON_BASE_Y 24

void mm_weapon_tick(MmWeapon *w, const MmWorld *world, const MmBody *player,
                    MmInput input, MmCamera camera, int muzzle_x, int muzzle_y)
{
    int i, kind, beam = 0, charging, release;
    MmBeam *b;
    MmRect body; /* Without the feet: slopes come into them. */
    w->fired = 0;
    if (w->cooldown) --w->cooldown;
    if (!input.shoot_held || input.shoot_pressed) w->repeating = 0;
    for (i = 0; i < MM_BEAM_COUNT; ++i) {
        if (w->beams[i].impact_ticks) --w->beams[i].impact_ticks;
        if (w->beams[i].active) advance(&w->beams[i], world, camera);
    }
    apply_cycle(w);
    kind = w->selected;
    /* The morph ball has no shot. Missiles fire on a new press only, as in the original. */
    charging = kind == MM_WEAPON_BEAM && (w->upgrades & MM_BEAM_CHARGED) && !player->ball;
    release = charging && !input.shoot_held && w->charge >= MM_CHARGE_TICKS;
    if (!charging || !input.shoot_held) w->charge = 0;
    else if (w->repeating && w->charge < MM_CHARGE_TICKS) ++w->charge;
    if (player->ball) return;
    /* With the Charge Beam a press shoots once and holding charges; without it, holding repeats. */
    if (!release && (kind != MM_WEAPON_BEAM ? !input.shoot_pressed || w->cooldown :
                     !input.shoot_held || w->cooldown || (charging && w->repeating))) return;
    if (!ammo_for(w, kind)) { w->selected = MM_WEAPON_BEAM; return; }
    b = free_beam(w);
    if (!b) return;
    {
        MmAim aim = player->aim;
        int dx = aim == MM_AIM_UP || aim == MM_AIM_DOWN ? 0 : player->facing_left ? -1 : 1;
        int dy = aim == MM_AIM_UP || aim == MM_AIM_DIAG_UP ? -1 :
                 aim == MM_AIM_DOWN || aim == MM_AIM_DIAG_DOWN ? 1 : 0;
        int px = mm_pixel(player->x), py = mm_pixel(player->y);
        int ex = muzzle_x - CANNON_BASE_X, ey = muzzle_y - CANNON_BASE_Y;
        int steps = ex < 0 ? -ex : ex, x = px + muzzle_x, y = py + muzzle_y, speed, hit_x, hit_y;
        if ((ey < 0 ? -ey : ey) > steps) steps = ey < 0 ? -ey : ey;
        speed = kind != MM_WEAPON_BEAM ? MM_SHOT_START_SPEED :
                dx && dy ? MM_BEAM_DIAGONAL_SPEED : MM_BEAM_SPEED;
        b->active = 1;
        body = (MmRect){px + player->hitbox.left, py + player->hitbox.top, px + player->hitbox.right, py + player->hitbox.bottom - 12};
        /* Trace from the body centre to the muzzle; never spawn beyond a wall. */
        if (!(w->upgrades & MM_BEAM_WAVE && kind == MM_WEAPON_BEAM) &&
            cannon_trace(world, body, px + CANNON_BASE_X, py + CANNON_BASE_Y, ex, ey, steps, &hit_x, &hit_y))
            impact(b, hit_x, hit_y);
        b->x = x * MM_UNIT; b->y = y * MM_UNIT;
        b->vx = dx * speed; b->vy = dy * speed;
        if (kind == MM_WEAPON_BEAM)
            beam = (w->upgrades & (MM_BEAM_ICE | MM_BEAM_WAVE)) | (release ? MM_BEAM_CHARGED : 0);
        b->beam = beam;
        b->age = 0;
        b->kind = kind;
        b->life = kind == MM_WEAPON_BEAM ? 60 : 0;
        b->damage = kind == MM_WEAPON_MISSILE ? MM_MISSILE_DAMAGE :
                    kind == MM_WEAPON_SUPER ? MM_SUPER_DAMAGE : beam_damage(beam);
        /* Measured in the original: a beam moves on its spawn tick, a missile does not; the
           sampled missile velocity is still $0100 on the frame it appears. */
        if (b->active && kind == MM_WEAPON_BEAM) advance(b, world, camera);
    }
    w->cooldown = kind == MM_WEAPON_MISSILE ? MM_MISSILE_COOLDOWN :
                  kind == MM_WEAPON_SUPER ? MM_SUPER_COOLDOWN :
                  w->repeating ? MM_BEAM_REPEAT : MM_BEAM_COOLDOWN;
    w->repeating = kind == MM_WEAPON_BEAM && !release;
    if (kind == MM_WEAPON_MISSILE) { if (!--w->missiles) w->selected = MM_WEAPON_BEAM; }
    else if (kind == MM_WEAPON_SUPER) { if (!--w->supers) w->selected = MM_WEAPON_BEAM; }
    w->fired = 1;
    w->fired_kind = kind;
    w->fired_beam = beam;
}
