#include "core/world.h"

/* Width = 2*5; heights = 2*{21,19,12,16,7,10}, from saved Mesen RAM traces.
   Standing/jumping/spinning share centre y+27. Ground crouch/ball keep feet y+48. */
const MmRect mm_samus_boxes[MM_BOX_COUNT] = {
    {15, 6, 25, 48}, {15, 8, 25, 46}, {15, 15, 25, 39},
    {15, 16, 25, 48}, {15, 34, 25, 48}, {15, 17, 25, 37}
};

int mm_tile(const MmWorld *w, int x, int y)
{
    short column = x, row = y, stride = w->columns;
    if (column < 0 || row < 0 || column >= stride || row >= w->rows) return 0;
#ifdef __m68k__
    { /* One instruction; the compiler calls the 32-bit multiply when it has already widened the row. */
        int place = row;
        __asm__("muls.w %1,%0" : "+d" (place) : "dm" (stride) : "cc");
        return w->tiles[place + column];
    }
#else
    return w->tiles[row * stride + column];
#endif
}

#ifdef __GNUC__
#define KEEP_OUT __attribute__((noinline))
#else
#define KEEP_OUT
#endif
/* The tiles few rectangles touch, out of the loop below so that they do not take its registers. column counts
   from the first tile of the rectangle, and rows_left are the ones after this. */
static KEEP_OUT int rare_tile(const MmWorld *w, const MmRect *r, int tile, short column, short rows_left)
{
    short top = (short)r->top, x = (short)(((short)r->left >> 3) + column) << 3, reach;
    if (tile >= MM_TILE_BLOCK) return !w->broken || !w->broken[tile - MM_TILE_BLOCK];
    /* A ceiling: below the first row, the rectangle covers the top of the tile. */
    if (rows_left != ((short)(r->bottom - 1) >> 3) - (top >> 3)) return 1;
    reach = tile == 4 ? (short)r->right - 1 - x : 7 - (short)r->left + x;
    return (top & 7) <= (reach > 7 ? 7 : reach);
}

/* The rows of a rectangle from its first one that touches a slope or a block, counted from 0. */
static KEEP_OUT int slope_blocked(const MmWorld *w, const MmRect *r, short from)
{
    short left = r->left, right = r->right - 1, bottom = r->bottom - 1, first = left >> 3, i;
    short count = (right >> 3) - first, top = (r->top >> 3) + from, rows = (bottom >> 3) - top;
    const unsigned char *row = w->tiles + top * w->columns + first;
    bottom -= top << 3; /* From here on, relative to the first row and column. */
    first <<= 3;
    left -= first; right -= first;
    for (;; row += w->columns, bottom -= MM_TILE) {
        const unsigned char *cell = row;
        for (i = 0; i <= count; ++i) {
            unsigned char tile = *cell++;
            if (tile == 1) continue; /* Open: most of them. */
            if (tile == 0) return 1;
            if (tile == 2) {
                short reach = right - (i << 3);
                if (bottom >= (reach > 7 ? 0 : 7 - reach)) return 1;
            } else if (tile == 3) {
                short reach = left - (i << 3);
                if (bottom >= (reach < 0 ? 0 : reach)) return 1;
            } else if (rare_tile(w, r, tile, i, rows)) return 1;
        }
        if (--rows < 0) return 0;
    }
}

/* The hottest function of the game: 16-bit arithmetic (no room reaches 32768 px), pointers instead of indices,
   and only what open and solid tiles need, which are nearly all: few registers to save and none in memory. */
int mm_rect_blocked(const MmWorld *w, MmRect r)
{
    const unsigned char *cell;
    short left = r.left, top = r.top, count, rows, skip, i, n;
    if (left < 0 || top < 0 || r.right > (short)(w->columns * MM_TILE) || r.bottom > (short)(w->rows * MM_TILE)) return 1;
    if (r.right <= left || r.bottom <= top) return 0;
    if (w->solid_count > 0) {
        const MmRect *s = w->solids;
        for (i = w->solid_count; i > 0; --i, ++s)
            if (left < s->right && r.right > s->left && top < s->bottom && r.bottom > s->top) return 1;
    }
    left >>= 3; top >>= 3; /* MM_TILE is 8 and nothing is negative here. */
    count = ((short)(r.right - 1) >> 3) - left;
    n = rows = ((short)(r.bottom - 1) >> 3) - top;
    skip = w->columns - count - 1;
    cell = w->tiles + top * w->columns + left;
    /* One lookup per tile instead of one per pixel. */
    do {
        i = count;
        do {
            unsigned char tile = *cell++;
            if (tile != 1) return !tile || slope_blocked(w, &r, rows - n);
        } while (--i >= 0);
        cell += skip;
    } while (--n >= 0);
    return 0;
}

/* Whether the body can go from pixel x to target at height y without touching anything on the way. */
static int clear_across(const MmWorld *w, const MmBody *b, int x, int target, int y)
{
    MmRect r = {(x < target ? x : target) + b->hitbox.left, y + b->hitbox.top,
                (x > target ? x : target) + b->hitbox.right, y + b->hitbox.bottom};
    return !mm_rect_blocked(w, r);
}

static int clear_down(const MmWorld *w, const MmBody *b, int x, int y, int target)
{
    MmRect r = {x + b->hitbox.left, (y < target ? y : target) + b->hitbox.top,
                x + b->hitbox.right, (y > target ? y : target) + b->hitbox.bottom};
    return !mm_rect_blocked(w, r);
}

int mm_blocked(const MmWorld *w, const MmBody *b, int x, int y)
{
    MmRect r = {x + b->hitbox.left, y + b->hitbox.top,
                x + b->hitbox.right, y + b->hitbox.bottom};
    return mm_rect_blocked(w, r);
}

void mm_body_init(MmBody *b, int x, int y, MmRect hitbox)
{
    b->x = x * MM_UNIT; b->y = y * MM_UNIT;
    b->vx = b->vy = 0; b->hitbox = hitbox;
    b->grounded = b->facing_left = b->jumped = 0;
    b->speed = b->run_extra = b->turn = b->slide = b->walking = b->falling = 0;
    b->wet = b->submerged = b->hang = b->back = 0;
    b->turn_pose_ticks = b->turn_pose_left = 0;
    b->moonwalk_enabled = b->moonwalk_ticks = b->moonwalk_jump = 0;
    b->can_space_jump = b->space_jumped = 0;
    b->can_morph = 1; b->jump_speed = MM_JUMP; b->wall_jump_speed = MM_WALL_JUMP;
    b->bomb_jump = b->bomb_push = 0;
    b->spin_jumping = b->stun = b->shoot_pose_timer = 0;
    b->aim = MM_AIM_FORWARD;
    b->jump_frame = 0; b->jump_frame_ticks = 3;
    b->ball = b->crouching = 0;
    b->crouch_latch = b->down_window = 0;
    b->takeoff = 0;
    b->state = MM_STATE_STAND;
    b->pose = MM_POSE_GROUND; b->pose_timer = 0;
    b->stand_box = hitbox;
    b->samus_hitboxes = 0;
}

void mm_samus_init(MmBody *b, int x, int y)
{
    mm_body_init(b, x, y, mm_samus_boxes[MM_BOX_STAND]);
    b->samus_hitboxes = 1;
    b->moonwalk_enabled = 1;
}

/* Crouch keeps the feet and drops the top by 2/5 of the standing height (40 -> 24 px). */
static MmRect crouch_box(const MmBody *b)
{
    MmRect s = b->stand_box;
    if (b->samus_hitboxes) return mm_samus_boxes[MM_BOX_CROUCH];
    s.top += (s.bottom - s.top) * 2 / 5;
    return s;
}

/* Ball is a square of 2/3 the standing width (24 -> 16 px), centred on the feet. */
static MmRect ball_box(const MmBody *b)
{
    MmRect s = b->stand_box;
    if (b->samus_hitboxes) return mm_samus_boxes[MM_BOX_BALL];
    int side = (s.right - s.left) * 2 / 3, cx = (s.left + s.right) / 2;
    MmRect r = {cx - side / 2, s.bottom - side, cx - side / 2 + side, s.bottom};
    return r;
}

static int box_blocked(const MmWorld *w, const MmBody *b, MmRect box, int dy)
{
    int x = mm_pixel(b->x), y = mm_pixel(b->y) + dy;
    MmRect r = {x + box.left, y + box.top, x + box.right, y + box.bottom};
    return mm_rect_blocked(w, r);
}

/* True if the body at its current position fits inside box. */
static int fits(const MmWorld *w, const MmBody *b, MmRect box)
{
    return !box_blocked(w, b, box, 0);
}

/* Expands from a ball. On a slope the larger box's lower corners sit in the surface, so the
   body may lift by up to a tile to fit. Returns 0 if no lift up to that makes room. */
static int expand_box(const MmWorld *w, MmBody *b, MmRect box)
{
    int lift, delta = 0;
    if (b->samus_hitboxes && !b->grounded)
        delta = (b->hitbox.top + b->hitbox.bottom - box.top - box.bottom) / 2;
    for (lift = 0; lift <= MM_TILE; ++lift) {
        if (!box_blocked(w, b, box, delta - lift)) {
            b->y += (delta - lift) * MM_UNIT;
            if (b->samus_hitboxes) b->hitbox = box;
            return 1;
        }
    }
    return 0;
}

/* Resize without clipping. Keep grounded feet; in the air keep the collision centre.
   The original air morph moves the centre down 9 px (crouch radius 16 -> ball 7).
   If an expansion cannot fit, retain the previous box until there is room. */
static int resize_samus(const MmWorld *w, MmBody *b, MmRect box, int morphing)
{
    int delta = b->grounded ? b->hitbox.bottom - box.bottom :
        (b->hitbox.top + b->hitbox.bottom - box.top - box.bottom) / 2;
    if (!morphing && box.left == b->hitbox.left && box.top == b->hitbox.top &&
        box.right == b->hitbox.right && box.bottom == b->hitbox.bottom) return 1;
    if (!b->grounded && morphing) delta += 9;
    if (box_blocked(w, b, box, delta)) return 0;
    b->y += delta * MM_UNIT;
    b->hitbox = box;
    return 1;
}

static MmRect samus_box(const MmBody *b)
{
    if (b->ball) return mm_samus_boxes[MM_BOX_BALL];
    if (b->pose == MM_POSE_UNMORPH && b->pose_timer) return mm_samus_boxes[MM_BOX_CROUCH];
    if (b->grounded) return mm_samus_boxes[b->crouching ? MM_BOX_CROUCH : MM_BOX_STAND];
    if (b->pose == MM_POSE_GROUND && !b->vy && !b->falling) return mm_samus_boxes[MM_BOX_STAND];
    if (b->pose == MM_POSE_WALL_KICK)
        return mm_samus_boxes[b->jumped ? MM_BOX_SPIN : MM_BOX_JUMP];
    if (b->spin_jumping) return mm_samus_boxes[MM_BOX_SPIN];
    return mm_samus_boxes[b->aim == MM_AIM_DOWN ? MM_BOX_AIR_DOWN : MM_BOX_JUMP];
}

/* True if a wall is within MM_WALL_REACH px on the side opposite to direction. */
static int wall_behind(const MmWorld *w, const MmBody *b, int direction)
{
    int d, x = mm_pixel(b->x), y = mm_pixel(b->y);
    for (d = 1; d <= MM_WALL_REACH; ++d)
        if (mm_blocked(w, b, x - direction * d, y)) return 1;
    return 0;
}

/* Whether the upper corner on the side of step is inside a sloped ceiling: much cheaper than mm_blocked. */
static int in_ceiling(const MmWorld *w, const MmBody *b, int x, int y, int step)
{
    short column = (short)(x + (step < 0 ? b->hitbox.left : b->hitbox.right - 1)), row = (short)(y + b->hitbox.top);
    int tile = mm_tile(w, column >> 3, row >> 3);
    return (tile == 4 || tile == 5) && (row & 7) <= (tile == 4 ? column & 7 : 7 - (column & 7));
}

/* Whether something stops the body one pixel away, up or down. Once a step was free, so is the place
   it led to, and only the row it adds has to be tested. */
static int row_blocked(const MmWorld *w, const MmBody *b, int x, int y, int step, int free)
{
    MmRect r = {x + b->hitbox.left, y + step + b->hitbox.top, x + b->hitbox.right, y + step + b->hitbox.bottom};
    if (free) { if (step < 0) r.bottom = r.top + 1; else r.top = r.bottom - 1; }
    return mm_rect_blocked(w, r);
}

/* mm_blocked, except that rows above clear_above are already known to be free. */
static int feet_blocked(const MmWorld *w, const MmBody *b, int x, int y, int clear_above)
{
    MmRect r = {x + b->hitbox.left, y + b->hitbox.top, x + b->hitbox.right, y + b->hitbox.bottom};
    if (clear_above > r.top) r.top = clear_above;
    return mm_rect_blocked(w, r);
}

/* Whether the 16x16 block of the original that holds this point is a floor slope. */
static int slope_block(const MmWorld *w, short x, short y)
{
    const unsigned char *cell;
    x = x >> 4 << 1; y = y >> 4 << 1;
    if (x < 0 || y < 0 || x + 1 >= w->columns || y + 1 >= w->rows) return 0;
    cell = w->tiles + y * w->columns + x;
    if ((unsigned char)(cell[0] - 2) < 2 || (unsigned char)(cell[1] - 2) < 2) return 1;
    cell += w->columns;
    return (unsigned char)(cell[0] - 2) < 2 || (unsigned char)(cell[1] - 2) < 2;
}

/* On the ground, the original moves Samus 3/4 of her speed while the edge she leads with is in a block with a
   45 degree slope, up or down; the speed itself does not change (docs/FISICA.md). The original stands on slopes with
   the middle of the body and the port with a corner, up to 5 px higher: when that changes the block, what is under
   the middle tells which one the original looks at. */
static int slope_drag(const MmWorld *w, const MmBody *b)
{
    short edge, feet, below, middle;
    int slope;
    if (!b->samus_hitboxes || !b->grounded || !b->vx || b->vy < 0) return b->vx;
    edge = mm_pixel(b->x + b->vx) + (b->vx > 0 ? b->hitbox.right - 1 : b->hitbox.left);
    feet = mm_pixel(b->y) + b->hitbox.bottom;
    slope = slope_block(w, edge, feet - 1);
    below = (feet + 4) & ~15;
    if (below >= feet && slope != slope_block(w, edge, below)) {
        MmRect r;
        middle = mm_pixel(b->x) + (b->hitbox.left + b->hitbox.right) / 2;
        r.left = middle; r.top = feet; r.right = middle + 1; r.bottom = below + 1;
        if (!mm_rect_blocked(w, r)) slope = !slope;
    }
    return slope ? b->vx - b->vx / 4 : b->vx;
}

void mm_move(const MmWorld *w, MmBody *b)
{
    int move = slope_drag(w, b);
    int clear_above = 0;
    int target, p, step, lift, x = mm_pixel(b->x), y = mm_pixel(b->y);
    int was_grounded = b->grounded;
    int hit_x = 0, hit_y = 0, free = 0;
    /* Rise before testing horizontal motion. At takeoff the feet still touch the
       slope: testing X there first mistakes its rising surface for a wall. */
    int rising = b->vy < 0;
    if (rising) {
        target = mm_pixel(b->y + b->vy);
        /* The whole way at once when it is free; pixel by pixel only to find what stops it. */
        for (p = y != target && clear_down(w, b, x, y, target) ? target : y; p != target;) {
            if (row_blocked(w, b, x, p, -1, free)) { b->vy = 0; hit_y = 1; break; }
            --p; free = 1;
        }
        b->y = hit_y ? p * MM_UNIT : b->y + b->vy;
        y = p;
    }
    target = mm_pixel(b->x + move);
    step = move < 0 ? -1 : 1;
    p = x != target && clear_across(w, b, x, target, y) ? target : x;
    /* On a slope every pixel is tested, up to twice. The body climbs at most a pixel for each one it advances,
       so what is above that, the whole way, is tested once, and each step is left with the feet alone. */
    if (p != target && was_grounded) {
        lift = target < x ? x - target : target - x;
        if (lift < b->hitbox.bottom - b->hitbox.top && clear_across(w, b, x, target, y - lift))
            clear_above = y - lift + b->hitbox.bottom;
    }
    while (p != target) {
        /* In the air a sloped ceiling pushes the body down instead of stopping it, as in the original. */
        if (!was_grounded && in_ceiling(w, b, p + step, y, step) && !mm_blocked(w, b, p + step, y + 1)) {
            ++y; b->y = y * MM_UNIT;
        } else if (feet_blocked(w, b, p + step, y, clear_above)) {
            /* One pixel steps follow 45 degree slopes in both directions. */
            for (lift = 1; lift <= (was_grounded ? 1 : 0); ++lift)
                if (!feet_blocked(w, b, p + step, y - lift, clear_above)) break;
            if (!was_grounded || lift > 1) { b->vx = 0; hit_x = 1; break; }
            y -= lift; b->y = y * MM_UNIT;
        }
        p += step;
    }
    b->x = hit_x ? p * MM_UNIT : b->x + move;
    x = p;
    target = rising ? y : mm_pixel(b->y + b->vy);
    step = b->vy < 0 ? -1 : 1;
    b->grounded = free = 0;
    for (p = y != target && clear_down(w, b, x, y, target) ? target : y; p != target;) {
        if (row_blocked(w, b, x, p, step, free)) {
            if (step > 0) b->grounded = 1;
            b->vy = 0; hit_y = 1; break;
        }
        p += step; free = 1;
    }
    /* Keeps the fraction when nothing was hit, also at speed 0 (the apex of a jump). */
    if (!rising) b->y = hit_y ? p * MM_UNIT : b->y + b->vy;
    /* Follow a descending slope, but release grounded immediately at ledges. Its first test is also the one that
       tells whether there is floor right below, so the last case is for a body that was in the air. */
    if (was_grounded && b->vy >= 0 && !b->grounded) {
        int distance = (b->vx < 0 ? -b->vx : b->vx) / MM_UNIT + 1;
        for (lift = 0; lift <= distance; ++lift) {
            if (row_blocked(w, b, x, p + lift, 1, lift)) {
                b->y = (p + lift) * MM_UNIT; b->vy = 0; b->grounded = 1; break;
            }
        }
    }
    else if (b->vy >= 0 && !b->grounded && row_blocked(w, b, x, mm_pixel(b->y), 1, y != target)) {
        b->grounded = 1; b->vy = 0; b->y = mm_pixel(b->y) * MM_UNIT;
    }
}

static MmState body_state(const MmBody *b)
{
    if (b->ball) return MM_STATE_BALL;
    if (b->grounded) return b->crouching ? MM_STATE_CROUCH : b->vx ? MM_STATE_WALK : MM_STATE_STAND;
    if (b->spin_jumping) return MM_STATE_SPIN;
    return b->vy < 0 || b->takeoff ? MM_STATE_JUMP : MM_STATE_FALL;
}

/* Up aims up, or up and forward with a direction. Down aims down in the air; on the ground it
   crouches instead, unless a direction makes it aim down and forward while walking. */
static MmAim body_aim(const MmBody *b, MmInput input)
{
    if (b->ball) return MM_AIM_FORWARD;
    if (input.aim_diagonal) return input.aim_diagonal < 0 ? MM_AIM_DIAG_UP : MM_AIM_DIAG_DOWN;
    if (input.aim_y < 0) return input.axis ? MM_AIM_DIAG_UP : MM_AIM_UP;
    if (input.aim_y > 0) {
        if (input.axis) return MM_AIM_DIAG_DOWN;
        if (!b->grounded) return MM_AIM_DOWN;
    }
    return MM_AIM_FORWARD;
}

/* The pose once no one-shot pose is running. */
static MmPose looping_pose(const MmBody *b)
{
    if (b->ball) return MM_POSE_BALL;
    if (b->grounded) return b->crouching ? MM_POSE_CROUCH : MM_POSE_GROUND;
    if (b->spin_jumping) return b->pose == MM_POSE_WALL_KICK ? MM_POSE_WALL_KICK : MM_POSE_SPIN;
    return b->vy < 0 || b->takeoff ? MM_POSE_JUMP_UP : MM_POSE_FALL;
}

/* Landings, crouching and standing up hold their pose for a while. The hold also ends when the
   body leaves the ground or, for the standing landing and the stand-up, when it starts walking. */
static void update_pose(MmBody *b, int was_grounded, int was_crouching, int was_ball)
{
    short drag = b->wet ? MM_WATER_FRAME_TICKS : 0;
    /* A body from mm_body_init has GROUND as its pose, so its first tick is not a landing. */
    if (b->grounded && !was_grounded && !b->ball && b->pose != MM_POSE_GROUND) {
        b->pose = b->spin_jumping ? MM_POSE_SPIN_LAND : MM_POSE_LAND;
        b->pose_timer = b->spin_jumping ? MM_SPIN_LAND_TICKS : MM_LAND_TICKS + 2 * drag;
    }
    if (b->grounded && b->crouching && !was_crouching) {
        b->pose = MM_POSE_CROUCH_DOWN; b->pose_timer = MM_CROUCH_DOWN_TICKS + drag;
    }
    if (b->grounded && !b->crouching && was_crouching) {
        b->pose = MM_POSE_STAND_UP; b->pose_timer = MM_STAND_UP_TICKS + drag;
    }
    /* After the crouch checks: morphing from a crouch curls up instead of standing up. */
    if (b->ball && !was_ball) { b->pose = MM_POSE_MORPH; b->pose_timer = MM_MORPH_TICKS + 2 * drag; }
    if (!b->ball && was_ball) { b->pose = MM_POSE_UNMORPH; b->pose_timer = MM_UNMORPH_TICKS + 2 * drag; }
    if (b->pose == MM_POSE_LAND && b->vx) b->pose_timer = 0;
    if (b->pose == MM_POSE_STAND_UP && b->vx) b->pose_timer = 0;
    if (!b->grounded && (b->pose == MM_POSE_LAND || b->pose == MM_POSE_SPIN_LAND ||
                         b->pose == MM_POSE_CROUCH_DOWN || b->pose == MM_POSE_STAND_UP)) b->pose_timer = 0;
    if (!b->pose_timer) b->pose = looping_pose(b);
}

static int min_int(int a, int b) { return a < b ? a : b; }
static int max_int(int a, int b) { return a > b ? a : b; }

/* Original normal-jump pose 4D/4E: the rise holds frame 1 until descending;
   frames 2, 3 and 4 last four ticks each, then frame 5 stays until landing.
   Fall pose 29/2A is reserved for walking off a ledge. */
static void update_jump_animation(MmBody *b)
{
    short drag = b->wet ? MM_WATER_FRAME_TICKS : 0;
    if (b->pose == MM_POSE_WALL_KICK) {
        if (!b->jumped && !--b->jump_frame_ticks) {
            if (b->jump_frame == 0) {
                b->jump_frame = 1; b->jump_frame_ticks = MM_WALL_KICK_START_TICKS + drag;
            } else {
                b->jump_frame = b->jump_frame == 1 || b->jump_frame == 10 ? 3 : b->jump_frame + 1;
                b->jump_frame_ticks = (b->jump_frame & 1 ? 3 : 2) + drag;
            }
        }
        return;
    }
    if (b->grounded || b->takeoff || b->spin_jumping || b->pose == MM_POSE_TAKEOFF) {
        b->jump_frame = 0; b->jump_frame_ticks = 3 + drag;
    } else if (b->vy <= 0) {
        if (b->jump_frame_ticks) --b->jump_frame_ticks;
        else b->jump_frame = 1;
    } else if (b->jump_frame < 2) {
        b->jump_frame = 2; b->jump_frame_ticks = 4 + drag;
    } else if (b->jump_frame < 5 && !--b->jump_frame_ticks) {
        ++b->jump_frame; b->jump_frame_ticks = 4 + drag;
    }
}

/* Horizontal speed, as measured in Super Metroid (docs/FISICA.md). speed is the base speed along the
   facing direction and run_extra the dash bonus on top of it; vx is their sum. */
static void steer(MmBody *b, int direction, int run_held)
{
    int facing = b->facing_left ? -1 : 1, nudge = 0, moved;
    short decel = b->wet ? MM_WATER_DECEL : MM_DECEL;
    if (b->takeoff && !b->spin_jumping) {
        /* A standing jump holds still through its takeoff; a spin takes off at the walking speed. */
        b->speed = b->run_extra = b->turn = b->slide = b->walking = 0;
        b->vx = 0;
        return;
    }
    if (b->turn && !b->ball) {
        /* After the tick it starts on, a turn slows down by 0.5 a tick to a tick at rest, where the body
           faces the new way. A spin turns there; a turn on the ground or in a normal jump or fall lasts
           MM_TURN_TICKS in all and only wobbles the new way for the rest, 0.75 px every other tick. */
        if (!b->turned) {
            b->speed = max_int(0, b->speed - decel); b->run_extra = 0;
            if (b->turn == 1 && b->speed) {
                /* Under water the turn ends before the body stops: its last tick still moves the old way. In the
                   air the speed left then counts for the new one. */
                b->vx = b->facing_left ? -b->speed : b->speed;
                b->facing_left = !b->facing_left; b->turn = b->walking = 0; b->turned = 1;
                if (b->grounded) b->speed = 0;
                return;
            }
            if (!b->speed) {
                b->turned = 1; b->facing_left = !b->facing_left;
                if (b->spin_jumping) b->turn = 1;
            }
        } else b->speed = b->speed ? 0 : MM_AIR_ACCEL;
        --b->turn;
        b->vx = b->facing_left ? -b->speed : b->speed;
        return;
    }
    /* A spin that reverses under water faces the new way at once, but takes long to stop going the old one. */
    if (!b->spin_jumping) b->back = 0;
    if (b->back && direction != -facing) {
        /* Two ticks at rest before it goes the new way; the 1 is the first of them. */
        b->back = b->back > decel ? b->back - decel : b->back > 1;
        b->vx = -facing * b->back;
        return;
    }
    if (b->wet && b->spin_jumping && !b->takeoff && !b->turn && direction == -facing && (b->back || b->speed)) {
        b->facing_left = !b->facing_left;
        facing = -facing;
        if (b->back) { b->speed = b->back; b->back = 0; } /* Reversed again: it still moves that way. */
        else {
            b->back = b->speed + b->run_extra; b->speed = b->run_extra = 0; /* This tick still steers the old way. */
            b->vx = -facing * b->back;
            return;
        }
    }
    if (direction == -facing && !b->ball && !(b->grounded && b->crouching) &&
        (b->speed || b->run_extra || !b->spin_jumping)) {
        /* The tick the opposite way is pressed still steers the old way, as the original does; a body at
           rest on the ground stays put. A spin at rest just faces the new way. */
        b->turn = MM_TURN_TICKS - 1 + (b->wet ? 3 * MM_WATER_FRAME_TICKS : 0); b->turned = b->slide = 0;
        if (!b->spin_jumping) {
            b->turn_pose_ticks = MM_TURN_POSE_TICKS + (b->wet ? 3 * MM_WATER_FRAME_TICKS : 0);
            b->turn_pose_left = b->facing_left;
        }
        direction = b->grounded && !b->walking ? 0 : facing;
    }
    if (b->grounded && !b->ball) {
        if (b->crouching || !direction) {
            /* Letting go slides on, slowing down, with one extra pixel a tick, as the original does. */
            if (b->walking && b->speed) {
                b->slide = 1;
                if (b->wet) b->speed += MM_WATER_ACCEL; /* That tick still speeds up. */
            }
            b->walking = b->run_extra = 0;
            if (b->slide) {
                /* The slide moves at the speed it had, then slows down for the next tick. A spin
                   jump from a slide takes off at that speed, without the extra pixel. */
                b->vx = facing * (b->speed + (b->takeoff ? 0 : MM_UNIT));
                if (b->speed) b->speed = max_int(0, b->speed - decel);
                else b->slide = 0;
                return;
            }
            b->speed = 0;
        } else if (!b->walking) {
            /* The first step from rest moves one pixel, then the walk accelerates from rest. */
            b->walking = 1; b->slide = b->speed = 0; nudge = MM_UNIT;
        } else if (b->wet) {
            b->speed = b->speed + MM_WATER_ACCEL >= MM_WATER_SNAP ? MM_SPEED : b->speed + MM_WATER_ACCEL;
            if (!run_held) b->run_extra = 0; /* The dash does not grow, but keeps what it had. */
        } else {
            b->speed += MM_WALK_ACCEL;
            if (b->speed > MM_WALK_SNAP) b->speed = MM_SPEED;
            b->run_extra = run_held ? min_int(b->run_extra + MM_RUN_ACCEL, MM_RUN_EXTRA_MAX) : 0;
        }
    } else if (b->grounded) {
        /* The ball rolls only while a direction is held and turns at once. */
        b->run_extra = b->turn = b->slide = b->walking = 0;
        if (!direction) b->speed = 0;
        else {
            if (direction != facing) { b->facing_left = direction < 0; b->speed = 0; }
            if (b->wet) b->speed = b->speed + MM_WATER_ACCEL >= MM_WATER_SNAP ? MM_SPEED : b->speed + MM_WATER_ACCEL;
            else b->speed = b->speed >= MM_BALL_SPEED ? MM_BALL_SPEED : b->speed + MM_AIR_ACCEL;
        }
    } else {
        int max = b->spin_jumping ? MM_SPIN_AIR_SPEED : b->falling || b->ball ? MM_FALL_AIR_SPEED : MM_JUMP_AIR_SPEED;
        if (b->ball && b->wet) max = MM_WATER_BALL_AIR_SPEED;
        b->slide = b->walking = 0;
        if (!direction && !b->spin_jumping) {
            /* A jump or a fall stops when the direction is let go; a spin carries on as if held. */
            b->speed = b->run_extra = 0;
        } else if (direction && direction != facing && (b->speed || b->run_extra)) {
            /* A ball in the air does not turn around: it slows down, then rolls the new way. */
            b->speed = max_int(0, b->speed - decel); b->run_extra = 0;
        } else {
            if (direction) b->facing_left = direction < 0;
            /* A fall alternates 1 and 1.75 px a tick: the original caps it before adding. */
            if (b->ball && b->wet) b->speed = min_int(b->speed + MM_WATER_ACCEL, max);
            else if (b->falling || b->ball) b->speed = b->speed > max ? max : b->speed + MM_AIR_ACCEL;
            else b->speed = min_int(b->speed + MM_AIR_ACCEL, max);
        }
    }
    moved = b->speed + b->run_extra + nudge;
    b->vx = b->facing_left ? -moved : moved;
}

/* The original option is enabled for production Samus. Grounded moonwalk keeps the
   measured frontal speed and cycle also when aiming diagonally (poses 75-78);
   jumping transitions still use the ordinary controls. */
static void steer_moonwalk(MmBody *b, int direction, MmInput input)
{
    int previous = b->moonwalk_ticks, vx = b->vx;
    int facing = b->facing_left ? -1 : 1;
    int active = b->moonwalk_enabled && b->grounded && !b->jumped && !b->ball &&
        !b->crouching && !b->turn && input.shoot_held && direction == -facing;
    if (active) {
        b->moonwalk_ticks = previous % (6 * MM_MOONWALK_FRAME_TICKS) + 1;
        b->vx = previous ? -facing * MM_MOONWALK_SPEED : 0;
        b->speed = b->run_extra = b->turn_pose_ticks = b->slide = b->walking = 0;
        return;
    }
    b->moonwalk_ticks = 0;
    steer(b, direction, input.run_held);
    /* Releasing the direction or fire consumes one last half-pixel before stopping/turning. */
    if (previous && b->grounded && !b->jumped && !b->ball && !b->crouching) b->vx = vx;
}

/* Gravity after the move, as in Super Metroid. The apex keeps one tick at speed 0, since the original
   keeps the speed and its direction apart, and a fall stops accelerating once it reaches MM_MAX_FALL. */
static void fall(MmBody *b)
{
    short gravity = b->wet ? MM_WATER_GRAVITY : MM_GRAVITY;
    if (b->hang) { b->hang = 0; return; }
    if (b->vy < 0 && b->vy + gravity >= 0) {
        b->hang = b->vy + gravity == 0; /* Coming exactly to rest, it turns around a tick later: always so under water. */
        b->vy = 0;
    }
    else if (b->vy < MM_MAX_FALL) b->vy += gravity;
}

/* The upgrades set the speeds of a jump in the air; under water it only matters which of the two it is. */
static int jump_speed(const MmBody *b)
{
    return !b->wet ? b->jump_speed : b->jump_speed > MM_JUMP ? MM_WATER_HIGH_JUMP : MM_WATER_JUMP;
}

static int wall_jump_speed(const MmBody *b)
{
    return !b->wet ? b->wall_jump_speed : b->wall_jump_speed > MM_WALL_JUMP ? MM_WATER_HIGH_WALL_JUMP : MM_WATER_WALL_JUMP;
}

void mm_body_bomb_jump(MmBody *b, int push)
{
    b->vy = b->wet ? -MM_WATER_BOMB_JUMP : -MM_BOMB_JUMP;
    b->grounded = 0;
    b->bomb_jump = 1; b->bomb_push = push;
}

void mm_tick(const MmWorld *w, MmBody *b, MmInput input)
{
    int direction = input.axis < 0 ? -1 : input.axis > 0 ? 1 : 0;
    int moving_before_jump = b->vx != 0, wall_jump, was_grounded = b->grounded, was_crouching = b->crouching;
    int was_ball = b->ball, was_wall_kick = b->pose == MM_POSE_WALL_KICK;
    int was_moonwalk = b->moonwalk_ticks > 0;
    int stunned = b->stun > 0;
    /* The place she starts the tick at decides, as in the original. */
    b->wet = b->submerged = 0;
    if (w->water) {
        short y = mm_pixel(b->y);
        b->wet = y + b->hitbox.bottom - 1 > w->water;
        b->submerged = y + b->hitbox.top > w->water;
    }
    if (stunned) --b->stun;
    if (b->pose_timer) --b->pose_timer;
    if (b->turn_pose_ticks) --b->turn_pose_ticks;
    if (b->moonwalk_jump && !b->turn_pose_ticks) b->moonwalk_jump = 0;
    b->jumped = !stunned && input.jump_pressed && b->grounded && !b->ball &&
        (!b->crouching || fits(w, b, b->stand_box));
    /* As in Super Metroid, only a jump while walking spins: from rest, even with a direction pressed on
       the same tick, the jump is a standing one. A jump during a slide, with no direction, still spins. */
    if (b->jumped) b->spin_jumping = moving_before_jump && (direction || b->slide);
    /* Jumping from a frontal moonwalk does not spin: it is the BF/C0 turn/jump
       transition (public technical guide; unmeasured, see HISTORICO 3.3.7). */
    if (b->jumped && was_moonwalk && !input.aim_y && !input.aim_diagonal) {
        b->spin_jumping = 0; b->moonwalk_jump = 1;
    }
    /* Wall jump, as in Super Metroid: only in a spin jump, touching a wall and pressing away from it.
       The kick turns the body the pressed way and accelerates from rest, with free steering. */
    wall_jump = !stunned && input.jump_pressed && !b->jumped && !b->grounded && !b->ball && b->spin_jumping &&
                direction && wall_behind(w, b, direction);
    if (wall_jump) {
        b->jumped = 1; b->spin_jumping = 1;
        b->facing_left = direction < 0; b->speed = b->run_extra = b->turn = b->back = 0;
    }
    b->space_jumped = !stunned && !wall_jump && b->can_space_jump && input.jump_pressed && !b->jumped &&
        !b->grounded && b->spin_jumping && !b->submerged && b->vy >= (b->wet ? MM_WATER_SPACE_JUMP_MIN : MM_SPACE_JUMP_MIN) &&
        b->vy <= MM_SPACE_JUMP_MAX;
    if (b->space_jumped) b->vy = -jump_speed(b);
    /* Shooting stops a spin; the cannon stays out while the shot is held and a moment after. */
    if (input.shoot_pressed) b->spin_jumping = 0;
    if (input.shoot_held && !b->ball) b->shoot_pose_timer = MM_SHOOT_POSE_TICKS;
    else if (b->shoot_pose_timer) --b->shoot_pose_timer;
    /* Crouching persists after releasing down, however long it was held. */
    if (b->grounded && !b->ball && input.aim_y > 0 && !direction && !input.shoot_held)
        b->crouch_latch = 1;
    if (b->jumped || !b->grounded || direction || input.up_pressed) b->crouch_latch = 0;
    /* Down pressed while crouched morphs, however long the crouch lasted, as in Super Metroid. Two presses
       less than MM_DOUBLE_TAP_TICKS apart also morph, on the ground or in the air. A shot that aims down
       is not a press. Unmorphing only needs room for the target box. */
    if (b->down_window) --b->down_window;
    if (input.down_pressed && !input.shoot_held && b->can_morph) {
        if (b->down_window || (b->crouching && b->grounded)) {
            b->ball = 1; b->spin_jumping = 0; b->down_window = b->crouch_latch = 0;
        }
        else b->down_window = MM_DOUBLE_TAP_TICKS;
    }
    /* Up or jump unmorphs without adding a jump impulse. On the ground it ends
       crouched; another up press stands up.
       Only the target box must fit, so low ceilings can allow crouch but forbid standing. */
    if (b->ball && (input.up_pressed || input.jump_pressed) &&
        expand_box(w, b, b->grounded || b->samus_hitboxes ? crouch_box(b) : b->stand_box)) {
        b->ball = 0;
        b->crouch_latch = b->grounded;
        b->down_window = 0;
        if (b->samus_hitboxes) { b->pose = MM_POSE_UNMORPH; b->pose_timer = MM_UNMORPH_TICKS + (b->wet ? 2 * MM_WATER_FRAME_TICKS : 0); }
    }
    /* Crouch needs no direction for a hold, and holds while a standing box would hit a ceiling. */
    b->crouching = b->grounded && !b->ball &&
        ((input.aim_y > 0 && !direction) || b->crouch_latch || (b->crouching && !fits(w, b, b->stand_box)));
    if (!b->samus_hitboxes)
        b->hitbox = b->ball ? ball_box(b) : b->crouching ? crouch_box(b) : b->stand_box;
    if (b->jumped && !wall_jump) b->takeoff = b->spin_jumping ? 1 : MM_JUMP_STILL + (b->wet ? MM_WATER_FRAME_TICKS : 0);
    if (stunned) {
        /* The throw runs on its own: no steering, so the knockback vx is not recomputed. */
        b->speed = b->run_extra = b->slide = b->walking = b->turn = 0;
    } else if (wall_jump) b->vx = 0;
    else steer_moonwalk(b, direction || !b->bomb_jump ? direction : b->bomb_push, input);
    if (b->jumped) {
        b->falling = 0;
        /* The kick arms its impulse now; movement starts on the following tick. */
        if (wall_jump) b->vy = -wall_jump_speed(b);
        else b->vy = 0;
        b->grounded = 0;
        /* A kick shows its own pose first, a spin goes straight into the spin, a standing jump shows its
           takeoff. A ball that jumps stays a ball. */
        b->pose = wall_jump ? MM_POSE_WALL_KICK : b->spin_jumping ? MM_POSE_SPIN : MM_POSE_TAKEOFF;
        b->pose_timer = b->spin_jumping ? 0 : MM_TAKEOFF_TICKS + (b->wet ? MM_WATER_FRAME_TICKS : 0);
        if (wall_jump) { b->jump_frame = 0; b->jump_frame_ticks = MM_WALL_KICK_START_TICKS + (b->wet ? MM_WATER_FRAME_TICKS : 0); }
        if (b->ball) { b->pose = MM_POSE_BALL; b->pose_timer = 0; }
        /* Frontal moonwalk jump: the BF/C0 pose (the turn strips) shows for six
           ticks with the old facing, over the normal jump. */
        if (b->moonwalk_jump) {
            b->turn_pose_ticks = MM_TURN_POSE_TICKS;
            b->turn_pose_left = b->facing_left;
        }
    }
    /* Releasing jump stops the ascent at once, also before the takeoff ends: a tap is a short hop.
       While thrown by a hit the upward knockback is preserved as well, so a tap does not cancel it. */
    if (b->bomb_jump && (b->vy >= 0 || !b->ball || b->grounded)) b->bomb_jump = 0;
    if (!stunned && !input.jump_held && !b->bomb_jump) { if (b->vy < 0) b->vy = 0; b->takeoff = 0; }
    /* A takeoff still moves along the ground, slopes included, and rises once it ends. */
    if (b->takeoff) b->grounded = 1;
    if (b->samus_hitboxes) {
        b->aim = body_aim(b, input);
        resize_samus(w, b, samus_box(b), b->ball && !was_ball);
    }
    if (!wall_jump) mm_move(w, b);
    if (b->takeoff) {
        b->grounded = 0;
        if (!--b->takeoff) b->vy = -jump_speed(b);
    } else if (!b->grounded && !wall_jump) fall(b);
    if (b->samus_hitboxes && b->grounded && !resize_samus(w, b, samus_box(b), 0) && !b->ball) {
        b->crouching = b->crouch_latch = 1;
        resize_samus(w, b, crouch_box(b), 0);
    }
    /* A wall stops the body; so does a landing, which then accelerates again from rest. Walking off a
       ledge is a fall, slower in the air than a jump. */
    if (!b->vx || (b->grounded && !was_grounded)) { b->back = b->speed = b->run_extra = b->slide = b->walking = 0; }
    if (b->grounded && !was_grounded) {
        /* A turn in mid water can still be going the old way, but it already looks the new one. */
        if (b->turn && !b->turned && b->wet) b->facing_left = !b->facing_left;
        b->turn = 0;
    }
    if (was_grounded && !b->grounded && !b->jumped) b->falling = 1;
    if (b->grounded) b->falling = 0;
    /* Before the spin flag is cleared: a landing needs to know whether it came from a spin. */
    update_pose(b, was_grounded, was_crouching, was_ball);
    if (was_wall_kick && b->pose != MM_POSE_WALL_KICK) {
        b->jump_frame = 0; b->jump_frame_ticks = 3;
    }
    update_jump_animation(b);
    if (b->grounded) b->spin_jumping = 0;
    if (b->ball || b->spin_jumping || b->pose == MM_POSE_WALL_KICK) b->turn_pose_ticks = 0;
    if (!b->grounded || b->ball || b->crouching) b->moonwalk_ticks = 0;
    b->state = body_state(b);
    b->aim = body_aim(b, input);
}

const char *mm_state_name(MmState state)
{
    static const char *const names[] = {"STAND", "WALK", "CROUCH", "BALL", "JUMP", "SPIN", "FALL"};
    return names[state];
}
