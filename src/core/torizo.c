#include "core/torizo.h"

#ifdef __m68k__
#pragma GCC optimize ("Os") /* One boss, once a tick: the room of the ROM is worth more than its speed. */
#endif

#define NEAR_CLAW 56
#define NEAR_JUMP 32
#define TURN_TICKS 72
#define JUMP_VX (3 * MM_UNIT)
#define JUMP_VY (-4 * MM_UNIT - MM_UNIT / 2)
#define GRAVITY 0x28
#define HOLD_TICKS 40
#define WAIT_TICKS 120 /* From the bombs to the first piece. */
#define FALL_TICKS 124 /* From the first piece to the Torizo. */
#define FLOOR 208
#define ORB_GRAVITY 0x12
#define ORB_RADIUS 7
#define FASTEST 0x1000 /* A shot that gets this fast goes away. */
#define WAVE_ACCELERATION 0x10
#define BLOW_TICKS 25
#define FIRST_FADE 6 /* Step of the waking list where its colors start to change. */
#define EXPLODING_TICKS 48
#define BLINKING_TICKS (14 * 16)
#define GONE_TICKS 64
#define DUST_X 24
#define DRIP_ODDS 0x8142 /* None of these bits: one tick out of 16. */
#define DRIP_GRAVITY 0x10
#define DRIP_SPLASH 8 /* Ticks of each of its three drawings. */
#define BELLY_DRIPS 6

/* How far it goes as a drawing shows up: waking up, and then walking. */
static const signed char wake_x[6] = {-9, -6, -7, 5, -16, -7}, wake_y[6] = {0, -6, -6, -7, 0, 0};
static const signed char walk[10] = {5, 0, 5, 19, 16, 7, 0, 7, 17, 18};
/* The eye lights up: tiles to show from each tick on. */
static const struct { unsigned char tick, patch; } eye[] = {
    {48, 0}, {80, 1}, {96, 2}, {104, 3}, {136, 0}, {140, 1}, {144, 2}, {148, 3}, {152, 0}, {156, 1}, {160, 2}, {164, 3}
};
#define EYE_TICKS 168
/* Pieces of the statue: corner, when each comes loose and how long it stays there. */
static const struct { short x, y; unsigned char tick, held; } stones[MM_TORIZO_STONES] = {
    {208, 160, 0, 128}, {224, 160, 48, 120}, {192, 176, 63, 104}, {208, 176, 77, 88}, {224, 176, 90, 72},
    {192, 192, 102, 64}, {208, 192, 113, 64}, {224, 192, 123, 64}
};
/* The blows of a claw, from the centre and facing left. */
static const signed char blow_x[10] = {-30, -40, -47, -31, -21, -1, -28, -43, -48, -31};
static const signed char blow_y[10] = {-52, -28, -11, 9, 21, 20, -52, -27, -10, 9};

static unsigned short next_random(MmTorizo *t) { return t->random = (unsigned short)(t->random * 5 + 0x11); }

void mm_torizo_init(MmTorizo *t, int present)
{
    int i;
    t->state = present ? MM_TORIZO_STATUE : MM_TORIZO_ABSENT;
    t->ticks = 0;
    t->x = MM_TORIZO_START_X * MM_UNIT; t->y = MM_TORIZO_START_Y * MM_UNIT;
    t->vx = t->vy = 0;
    t->facing_left = 1;
    t->health = MM_TORIZO_HEALTH;
    t->flash = t->hold = t->turn = t->step_ticks = t->fade = t->flying = 0;
    t->list = t->resume_list = MM_TORIZO_WAKE;
    t->step = t->resume_step = t->belly = t->headless = 0;
    t->frame = MM_TORIZO_STATUE_FRAME;
    t->patches = 0;
    t->random = 0x61;
    t->prize_x = t->prize_y = t->prizes = t->dripping = 0;
    for (i = 0; i < MM_TORIZO_DRIP_MAX; ++i) t->drips[i].age = 0;
    for (i = 0; i < MM_TORIZO_SHOT_MAX; ++i) t->shots[i].kind = 0;
}

static void enter(MmTorizo *t, int state) { t->state = state; t->ticks = 0; }

void mm_torizo_wake(MmTorizo *t) { if (t->state == MM_TORIZO_STATUE) enter(t, MM_TORIZO_CRUMBLING); }

int mm_torizo_shown(const MmTorizo *t)
{
    if (t->state == MM_TORIZO_BLINKING) return !(t->ticks & 2);
    return t->state >= MM_TORIZO_EYE && t->state <= MM_TORIZO_EXPLODING;
}

/* Air, for something as small as a point. */
static int open_at(const MmWorld *w, int x, int y)
{
    int tile = mm_tile(w, x >> 3, y >> 3);
    return tile && (tile < MM_TILE_BLOCK || w->broken[tile - MM_TILE_BLOCK]);
}

/* Goes d pixels, or up to a wall. Only what it moves into is tested. Returns whether something stopped it. */
static int travel(MmTorizo *t, const MmWorld *w, int d, int down)
{
    int x = mm_pixel(t->x), y = mm_pixel(t->y), free = 0, stopped, whole = d < 0 ? -d : d, size = whole, next = whole;
    if (!d) return 0;
    do { /* The whole way at first, and then halves of what is left. */
        MmRect r = {(short)(x - MM_TORIZO_RADIUS_X), (short)(y - MM_TORIZO_RADIUS_Y), (short)(x + MM_TORIZO_RADIUS_X), (short)(y + MM_TORIZO_RADIUS_Y)};
        int far_ = d < 0 ? -next : next, near_ = d < 0 ? -free : free;
        if (down) {
            if (d > 0) { r.top = (short)(r.bottom + near_); r.bottom = (short)(r.bottom + far_); }
            else { r.bottom = (short)(r.top + near_); r.top = (short)(r.top + far_); }
        } else if (d > 0) { r.left = (short)(r.right + near_); r.right = (short)(r.right + far_); }
        else { r.right = (short)(r.left + near_); r.left = (short)(r.left + far_); }
        if (mm_rect_blocked(w, r)) size = next - 1;
        else free = next;
        next = (free + size + 1) >> 1;
    } while (free < size);
    stopped = free != whole;
    if (down) t->y += (d < 0 ? -free : free) * MM_UNIT;
    else t->x += (d < 0 ? -free : free) * MM_UNIT;
    return stopped;
}

static void show(MmTorizo *t)
{
    const MmTorizoStep *step = &mm_torizo_lists[t->list][t->step];
    t->frame = step->frame;
    t->step_ticks = step->ticks;
}

static void play(MmTorizo *t, int list, int step)
{
    t->list = (unsigned char)list;
    t->step = (unsigned char)step;
    show(t);
}

/* The two halves of its walk, or of its run, take turns; the second goes with the limbs of the first ahead. */
static int walking(const MmTorizo *t, int second) { return (t->headless ? MM_TORIZO_RUN_A : MM_TORIZO_WALK_A) + second; }

static void turn(MmTorizo *t)
{
    t->turn = 0;
    play(t, t->headless ? MM_TORIZO_RUN_TURN : MM_TORIZO_TURN, 0);
}

static int ahead(const MmTorizo *t, int target) { return (target < mm_pixel(t->x)) == t->facing_left; }

static int throw_shot(MmTorizo *t, int kind, int dx, int dy, int vx, int vy)
{
    int i;
    for (i = 0; i < MM_TORIZO_SHOT_MAX; ++i) {
        MmTorizoShot *s = &t->shots[i];
        if (s->kind) continue;
        s->kind = (short)kind; s->age = 0;
        s->x = t->x + (t->facing_left ? -dx : dx) * MM_UNIT;
        s->y = t->y + dy * MM_UNIT;
        s->vx = (short)(t->facing_left ? -vx : vx);
        s->vy = (short)vy;
        ++t->flying;
        return i;
    }
    return -1;
}

static void drip(MmTorizo *t, int vx, int vy)
{
    int i;
    for (i = 0; i < MM_TORIZO_DRIP_MAX; ++i) {
        MmTorizoDrip *d = &t->drips[i];
        if (d->age) continue;
        d->age = 1; d->splash = 0;
        d->x = t->x + ((t->facing_left ? -8 : 8) + (next_random(t) & 3)) * MM_UNIT;
        d->y = t->y + ((next_random(t) & 3) - 5) * MM_UNIT;
        d->vx = (short)(t->facing_left ? -vx : vx);
        d->vy = (short)vy;
        ++t->dripping;
        return;
    }
}

static void tick_drips(MmTorizo *t, const MmWorld *w)
{
    int i;
    if (!t->dripping) return;
    for (i = 0; i < MM_TORIZO_DRIP_MAX; ++i) {
        MmTorizoDrip *d = &t->drips[i];
        if (!d->age) continue;
        ++d->age;
        if (d->splash) {
            if (++d->splash <= 3 * DRIP_SPLASH) continue;
        } else {
            d->vx = (short)(d->vx > 4 ? d->vx - 4 : d->vx < -4 ? d->vx + 4 : 0);
            d->x += d->vx; d->y += d->vy;
            if (open_at(w, mm_pixel(d->x), mm_pixel(d->y))) { d->vy += DRIP_GRAVITY; continue; }
            if (d->vy > 0) {
                d->y = ((mm_pixel(d->y) & ~7) - 3) * MM_UNIT;
                d->splash = 1;
                continue;
            }
        }
        d->age = 0;
        --t->dripping;
    }
}

int mm_torizo_drip_look(const MmTorizoDrip *d) { return d->splash ? 1 + (d->splash - 1) / DRIP_SPLASH : 0; }

/* What a step does as it shows up; resumed: the claw it led to has just ended. */
static void act(MmTorizo *t, const MmWorld *w, int target, MmEffects *effects, int resumed, int *events)
{
    const MmTorizoStep *step = &mm_torizo_lists[t->list][t->step];
    int distance = target - mm_pixel(t->x), front = ahead(t, target), i;
    if (!step->flags) return;
    if (distance < 0) distance = -distance;
    if (step->flags & MM_TORIZO_THUD) *events |= MM_TORIZO_SOUND_THUD;
    if (step->flags & MM_TORIZO_CRY) *events |= MM_TORIZO_SOUND_CRY;
    if (t->state == MM_TORIZO_FIGHTING && !resumed && step->flags & MM_TORIZO_NEAR && distance < NEAR_CLAW && front) {
        t->resume_list = t->list; t->resume_step = t->step;
        play(t, t->list == walking(t, 0) ? MM_TORIZO_CLAW_A : MM_TORIZO_CLAW_B, 0);
        return;
    }
    if (step->flags & MM_TORIZO_BACK && distance < NEAR_JUMP && front) {
        t->resume_list = t->list;
        t->vx = t->facing_left ? JUMP_VX : -JUMP_VX;
        t->vy = JUMP_VY;
        play(t, MM_TORIZO_JUMP, 0);
        return;
    }
    if (step->flags & MM_TORIZO_SPIT) for (i = 0; i < 3; ++i)
        throw_shot(t, MM_TORIZO_ORB, 27, -40, 0x190 + (next_random(t) & 255) - 128, -0x1A0 + (next_random(t) & 255) - 128);
    if (step->flags & MM_TORIZO_WAVE) {
        throw_shot(t, MM_TORIZO_CRESCENT, 32, next_random(t) & 1 ? -12 : 20, 0x270, 0);
        *events |= MM_TORIZO_SOUND_WAVE;
    }
    if (step->flags & MM_TORIZO_CLAW) {
        i = throw_shot(t, MM_TORIZO_BLOW, -blow_x[step->arg], blow_y[step->arg], 0, 0);
        if (i >= 0) mm_effect_add(effects, MM_EFFECT_EXPLOSION, mm_pixel(t->shots[i].x), mm_pixel(t->shots[i].y), 0);
        *events |= MM_TORIZO_SOUND_BLAST;
    }
    if (step->flags & MM_TORIZO_STEP) {
        if (t->state == MM_TORIZO_RISING) {
            t->x += wake_x[step->arg] * MM_UNIT;
            t->y += wake_y[step->arg] * MM_UNIT;
        } else {
            if (travel(t, w, t->facing_left ? -walk[step->arg] : walk[step->arg], 0)) { turn(t); return; }
            if (!ahead(t, target) && !t->turn) t->turn = TURN_TICKS;
        }
    }
}

/* The end of a list. Returns 1 when the drawing stays. */
static int follow(MmTorizo *t, const MmWorld *w, int target, int *resumed)
{
    switch (t->list) {
    case MM_TORIZO_WAKE:
        enter(t, MM_TORIZO_FIGHTING);
        play(t, MM_TORIZO_WALK_B, 0);
        break;
    case MM_TORIZO_WALK_A: case MM_TORIZO_RUN_A: case MM_TORIZO_WALK_B: case MM_TORIZO_RUN_B: {
        int second = t->list == MM_TORIZO_WALK_B || t->list == MM_TORIZO_RUN_B, step = walk[second ? 0 : 5];
        if (travel(t, w, t->facing_left ? -step : step, 0)) { turn(t); break; }
        if (!ahead(t, target) && !t->turn) t->turn = TURN_TICKS;
        play(t, walking(t, !second), 0);
        break;
    }
    case MM_TORIZO_TURN: case MM_TORIZO_RUN_TURN:
        t->facing_left = !t->facing_left;
        play(t, walking(t, 0), 0);
        break;
    case MM_TORIZO_CLAW_A: case MM_TORIZO_CLAW_B:
        play(t, t->resume_list, t->resume_step);
        *resumed = 1;
        break;
    case MM_TORIZO_JUMP: case MM_TORIZO_FALL: /* In the air: tick_jump ends it. */
        t->step = (unsigned char)(mm_torizo_lengths[t->list] - 1);
        show(t);
        return 1;
    default: /* What it throws. */
        play(t, walking(t, t->list == MM_TORIZO_SPIT_B || t->list == MM_TORIZO_WAVES_B), 0);
        break;
    }
    return 0;
}

static void tick_list(MmTorizo *t, const MmWorld *w, int target, MmEffects *effects, int *events)
{
    int resumed = 0;
    if (--t->step_ticks > 0) return;
    if (t->step + 1 < mm_torizo_lengths[t->list]) { ++t->step; show(t); }
    else if (follow(t, w, target, &resumed)) return;
    if (t->state == MM_TORIZO_RISING && t->step >= FIRST_FADE && t->fade < MM_TORIZO_FADE_STEPS - 1) ++t->fade;
    act(t, w, target, effects, resumed, events);
}

/* The leap back; the landing leads to what it throws, or back to the run without a head. */
static void tick_jump(MmTorizo *t, const MmWorld *w, int target, int missiles, MmEffects *effects, int *events)
{
    int second = t->resume_list == MM_TORIZO_WALK_B || t->resume_list == MM_TORIZO_RUN_B, y = t->y + t->vy;
    travel(t, w, t->vx >> 8, 0);
    if (!travel(t, w, mm_pixel(y) - mm_pixel(t->y), 1)) t->y = y;
    else if (t->vy > 0) {
        int x = mm_pixel(t->x), feet = mm_pixel(t->y) + MM_TORIZO_RADIUS_Y;
        t->vx = t->vy = 0;
        *events |= MM_TORIZO_SOUND_THUD | MM_TORIZO_SHAKES;
        mm_effect_add(effects, MM_EFFECT_DUST, x - DUST_X, feet, 0);
        mm_effect_add(effects, MM_EFFECT_DUST, x + DUST_X, feet, 0);
        if (t->headless) play(t, walking(t, second), 0);
        else if (missiles < 5 || ((target >> 1) + t->random) & 8) play(t, second ? MM_TORIZO_SPIT_B : MM_TORIZO_SPIT_A, 0);
        else play(t, second ? MM_TORIZO_WAVES_B : MM_TORIZO_WAVES_A, 0);
        next_random(t);
        return;
    }
    t->vy += GRAVITY;
    if (t->vy >= 0 && t->list == MM_TORIZO_JUMP) play(t, MM_TORIZO_FALL, 0);
}

static void tick_shots(MmTorizo *t, const MmWorld *w, MmEffects *effects, int *events)
{
    int i, x, y, reach;
    if (!t->flying) return;
    for (i = 0; i < MM_TORIZO_SHOT_MAX; ++i) {
        MmTorizoShot *s = &t->shots[i];
        if (!s->kind) continue;
        ++s->age;
        if (s->kind == MM_TORIZO_BLOW) {
            if (s->age >= BLOW_TICKS) mm_torizo_shot_end(t, i);
            continue;
        }
        s->x += s->vx; s->y += s->vy;
        reach = s->kind == MM_TORIZO_ORB ? ORB_RADIUS : 3;
        x = mm_pixel(s->x) + (s->vx < 0 ? -reach : reach);
        y = mm_pixel(s->y);
        if (!open_at(w, x, y) || (s->kind == MM_TORIZO_ORB && !open_at(w, mm_pixel(s->x), y + (s->vy < 0 ? -reach : reach)))) {
            x = mm_pixel(s->x);
            if (s->kind == MM_TORIZO_ORB) mm_effect_add(effects, MM_EFFECT_EXPLOSION, x, y, 0);
            else {
                mm_effect_add(effects, MM_EFFECT_EXPLOSION, x, y - 12, 0);
                mm_effect_add(effects, MM_EFFECT_EXPLOSION, x, y + 12, 0);
            }
            *events |= MM_TORIZO_SOUND_BLAST;
            mm_torizo_shot_end(t, i);
            continue;
        }
        if (s->kind == MM_TORIZO_ORB) s->vy += ORB_GRAVITY;
        else s->vx += s->vx < 0 ? -WAVE_ACCELERATION : WAVE_ACCELERATION;
        if (s->vy >= FASTEST || s->vx >= FASTEST || s->vx <= -FASTEST) mm_torizo_shot_end(t, i);
    }
}

/* An explosion somewhere on it. */
static void burst(MmTorizo *t, MmEffects *effects, int x, int y, int width, int height, int *events)
{
    unsigned short r = next_random(t);
    x += (r & 0x7F) * width / 128 - width / 2;
    y += (r >> 8 & 0x7F) * height / 128 - height / 2;
    mm_effect_add(effects, MM_EFFECT_EXPLOSION, x, y, 0);
    *events |= MM_TORIZO_SOUND_BLAST;
}

/* Its belly opens, and later its head goes. Between hits, as the original does it. */
static void break_apart(MmTorizo *t)
{
    if (t->headless || t->health >= MM_TORIZO_BELLY_HEALTH) return;
    if (!t->belly) {
        t->belly = 1;
        t->hold = t->flash = HOLD_TICKS;
    } else if (t->health < MM_TORIZO_HEADLESS_HEALTH) {
        t->headless = 1;
        t->hold = t->flash = HOLD_TICKS;
    }
}

static void tick_fight(MmTorizo *t, const MmWorld *w, int target, int missiles, MmEffects *effects, int *events)
{
    int still = t->flash > 0;
    if (t->belly && !t->hold && !(next_random(t) & DRIP_ODDS)) drip(t, 0, 0x30 + (next_random(t) & 31));
    if (t->flash) --t->flash;
    if (t->hold) {
        int x = mm_pixel(t->x), y = mm_pixel(t->y);
        if (!(t->hold & 7)) burst(t, effects, x + (t->facing_left ? -10 : 10), y - (t->headless ? 34 : 10), 24, 20, events);
        if (!--t->hold) {
            t->patches |= 1 << (t->headless ? MM_TORIZO_PATCH_HEAD : MM_TORIZO_PATCH_BELLY);
            /* A pixel a tick, up and ahead, 45 degrees give or take 11. */
            if (!t->headless) for (x = 0; x < BELLY_DRIPS; ++x) {
                y = ((next_random(t) & 15) - 8) * 9 / 2;
                drip(t, 181 + y, y - 181);
            }
            if (t->headless && t->list != MM_TORIZO_JUMP && t->list != MM_TORIZO_FALL) turn(t);
        }
        return;
    }
    if (!still) {
        break_apart(t);
        if (t->hold) return;
        if (t->list == MM_TORIZO_JUMP || t->list == MM_TORIZO_FALL) tick_jump(t, w, target, missiles, effects, events);
        else if (t->turn && t->list != MM_TORIZO_TURN && t->list != MM_TORIZO_RUN_TURN &&
                 (t->list == walking(t, 0) || t->list == walking(t, 1)) && !--t->turn) { turn(t); return; }
    }
    tick_list(t, w, target, effects, events);
}

int mm_torizo_tick(MmTorizo *t, const MmWorld *w, int target, int missiles, MmEffects *effects)
{
    int events = 0, i;
    if (t->state <= MM_TORIZO_STATUE || (t->state == MM_TORIZO_BEATEN && !t->prizes)) return 0;
    ++t->ticks;
    tick_shots(t, w, effects, &events);
    tick_drips(t, w);
    switch (t->state) {
    case MM_TORIZO_CRUMBLING:
        if (t->ticks == WAIT_TICKS + FALL_TICKS) { events |= MM_TORIZO_STATUE_FALLS; enter(t, MM_TORIZO_EYE); }
        break;
    case MM_TORIZO_EYE:
        for (i = 0; i < (int)(sizeof eye / sizeof eye[0]); ++i)
            if (eye[i].tick == t->ticks) t->patches |= 1 << (MM_TORIZO_PATCH_EYE_1 + eye[i].patch);
        if (t->ticks == EYE_TICKS) { enter(t, MM_TORIZO_RISING); play(t, MM_TORIZO_WAKE, 0); }
        break;
    case MM_TORIZO_RISING:
        tick_list(t, w, target, effects, &events);
        break;
    case MM_TORIZO_FIGHTING:
        tick_fight(t, w, target, missiles, effects, &events);
        break;
    case MM_TORIZO_EXPLODING:
        if (t->flash) --t->flash;
        if (t->ticks % 6 == 1) burst(t, effects, mm_pixel(t->x), mm_pixel(t->y), 48, 80, &events);
        if (t->ticks == EXPLODING_TICKS) { t->flash = 0; enter(t, MM_TORIZO_BLINKING); }
        break;
    case MM_TORIZO_BLINKING:
        if ((t->ticks & 7) == 1) burst(t, effects, mm_pixel(t->x), mm_pixel(t->y), 48, 80, &events);
        if (t->ticks == BLINKING_TICKS) enter(t, MM_TORIZO_GONE);
        break;
    case MM_TORIZO_GONE:
        if (t->ticks < GONE_TICKS) break;
        events |= MM_TORIZO_WON;
        t->prizes = MM_TORIZO_PRIZES;
        enter(t, MM_TORIZO_BEATEN);
        break;
    default: { /* MM_TORIZO_BEATEN: a prize a tick, over the middle of the room. */
        unsigned short r = next_random(t);
        t->prize_x = (short)(64 + (r & 127));
        t->prize_y = (short)(96 + (r >> 8 & 63));
        --t->prizes;
        events |= MM_TORIZO_PRIZE;
        break;
    }
    }
    return events;
}

int mm_torizo_touches(const MmTorizo *t, const MmRect *box)
{
    const MmTorizoFrame *f = &mm_torizo_frames[t->frame];
    int x, y;
    if (t->state != MM_TORIZO_FIGHTING) return 0;
    x = mm_pixel(t->x); y = mm_pixel(t->y);
    if (y + f->top >= box->bottom || y + f->bottom <= box->top) return 0;
    if (t->facing_left) return x + f->left < box->right && x + f->right > box->left;
    return x - f->right < box->right && x - f->left > box->left;
}

int mm_torizo_hurt(MmTorizo *t, int damage)
{
    if (t->state != MM_TORIZO_FIGHTING || t->flash) return 0;
    t->flash = MM_TORIZO_FLASH_TICKS;
    t->health = (short)(t->health > damage ? t->health - damage : 0);
    if (!t->health) {
        int i;
        for (i = 0; i < MM_TORIZO_SHOT_MAX; ++i) if (t->shots[i].kind) mm_torizo_shot_end(t, i);
        t->flash = EXPLODING_TICKS;
        enter(t, MM_TORIZO_EXPLODING);
    }
    return 1;
}

int mm_torizo_shot_at(const MmTorizo *t, const MmRect *box, int orbs_only)
{
    static const signed char radius[4][2] = {{0, 0}, {ORB_RADIUS, ORB_RADIUS}, {3, 20}, {16, 16}};
    int i, x, y;
    if (!t->flying) return -1;
    for (i = 0; i < MM_TORIZO_SHOT_MAX; ++i) {
        const MmTorizoShot *s = &t->shots[i];
        const signed char *r = radius[s->kind];
        if (!s->kind || (orbs_only && s->kind != MM_TORIZO_ORB)) continue;
        x = mm_pixel(s->x); y = mm_pixel(s->y);
        if (x - r[0] < box->right && x + r[0] > box->left && y - r[1] < box->bottom && y + r[1] > box->top) return i;
    }
    return -1;
}

void mm_torizo_shot_end(MmTorizo *t, int shot) { t->shots[shot].kind = 0; --t->flying; }

int mm_torizo_stone(const MmTorizo *t, int stone, short *x, short *y)
{
    int tick = t->state == MM_TORIZO_CRUMBLING ? t->ticks - WAIT_TICKS : t->state == MM_TORIZO_EYE ? t->ticks + FALL_TICKS : -1;
    int fallen;
    if (tick < stones[stone].tick) return 0;
    fallen = tick - stones[stone].tick - stones[stone].held;
    *x = stones[stone].x;
    *y = stones[stone].y;
    if (fallen > 0) *y = (short)(*y + ((fallen * 0x100 + 8 * fallen * (fallen + 1)) >> 8));
    return *y < FLOOR - 8;
}

int mm_torizo_look(const MmTorizoShot *s)
{
    if (s->kind == MM_TORIZO_ORB) return MM_TORIZO_LOOK_ORB;
    if (s->kind != MM_TORIZO_CRESCENT) return -1;
    return s->age < 6 ? MM_TORIZO_LOOK_WAVE_1 : s->age < 12 ? MM_TORIZO_LOOK_WAVE_2 : MM_TORIZO_LOOK_WAVE_3;
}
