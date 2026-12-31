#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "core/world.h"
#include "core/weapon.h"
#include "core/worldmap.h"
#include "core/doorlock.h"
#include "core/hud.h"
#include "core/health.h"
#include "core/enemy.h"
#include "core/drop.h"
#include "core/torizo.h"
#include "core/watcher.h"
#include "core/ship.h"
#include "core/effect.h"
#include "core/item.h"
#include "core/save.h"
#include "core/bomb.h"
#include "core/block.h"
#include "world_map.h"
#include "out/maps.h"
#include "out/sm_hitboxes.h"
#include "out/sm_beams.h"
#include "out/sm_missiles.h"
#include "out/sm_wall.h"
#include "out/sm_moonwalk.h"
#include "out/sm_water.h"

static unsigned char tiles[64 * 32];
/* Rows one after the other, for the maps of the tests. */
static unsigned short rows_16[16], rows_64[128], rows_160[162], rows_256[64], rows_288[156];
#define PLAIN(rows, columns) for (i = 0; i < (int)(sizeof(rows) / sizeof(rows[0])); ++i) rows[i] = (unsigned short)(i * (columns))
static MmWorld world = {tiles, rows_64, 64, 32, 0, 0};
static MmRect box = {0, 0, 8, 16};
static MmInput idle = {0};
static void reset(void) { memset(tiles, 1, sizeof tiles); }
static void floor_at(int row) {
    int x, y;
    for (y = row; y < 32; ++y) for (x = 0; x < 64; ++x) tiles[y * 64 + x] = 0;
}
/* Ticks once and returns how far the body moved, in Q24.8. */
static int step_dx(MmBody *b, MmInput input) {
    int x = b->x;
    mm_tick(&world, b, input);
    return b->x - x;
}
/* Compares the movement of count ticks against the Super Metroid trace, in 1/256 px. */
static void expect_dx(MmBody *b, MmInput input, const int *expected, int count) {
    int i, dx;
    for (i = 0; i < count; ++i) {
        dx = step_dx(b, input);
        if (dx != expected[i]) fprintf(stderr, "tick %d: moved %d, Super Metroid %d\n", i, dx, expected[i]);
        assert(dx == expected[i]);
    }
}
static void movement(void) {
    MmBody left, right;
    MmInput l = {.axis = -1}, r = {.axis = 1}, run = {.axis = 1, .run_held = 1};
    /* Super Metroid, measured: one pixel, +0.1875 a tick up to 1.875, then 2.75 (docs/FISICA.md). */
    static const int walk[] = {256, 48, 96, 144, 192, 240, 288, 336, 384, 432, 480, 704, 704};
    /* Letting go slides 16 px: 0.5 less each tick, plus one pixel a tick. */
    static const int slide[] = {960, 832, 704, 576, 448, 320, 256, 0, 0};
    /* Turning around keeps the old speed for a tick, slows down to rest, then walks the new way. */
    static const int turn[] = {704, 576, 448, 320, 192, 64, 0, -256, -48, -96};
    /* From rest it wobbles the new way for 7 ticks before the first step. */
    static const int turn_rest[] = {0, 0, -192, 0, -192, 0, -192, -256, -48};
    int i, origin = 256 * MM_UNIT;
    reset(); floor_at(30);
    mm_body_init(&left, 256, 224, box); mm_tick(&world, &left, idle);
    right = left; left.facing_left = 1;
    for (i = 0; i < 80; ++i) {
        mm_tick(&world, &left, l); mm_tick(&world, &right, r);
        assert(origin - left.x == right.x - origin);
    }
    mm_body_init(&right, 256, 224, box); mm_tick(&world, &right, idle);
    expect_dx(&right, r, walk, 13);
    expect_dx(&right, idle, slide, 9);
    for (i = 0; i < 20; ++i) mm_tick(&world, &right, r);
    expect_dx(&right, l, turn, 10);
    assert(right.facing_left);
    mm_body_init(&right, 256, 224, box); mm_tick(&world, &right, idle);
    expect_dx(&right, l, turn_rest, 9);
    assert(right.facing_left);
    /* The dash adds 1/16 a tick from the first accelerating tick: 4.75 px/tick after 32 ticks. */
    mm_body_init(&right, 256, 224, box); mm_tick(&world, &right, idle);
    mm_tick(&world, &right, run);
    for (i = 1; i <= 32; ++i) { mm_tick(&world, &right, run); assert(right.run_extra == i * MM_RUN_ACCEL); }
    assert(step_dx(&right, run) == MM_SPEED + MM_RUN_EXTRA_MAX);
    assert(mm_pixel(-1) == -1 && mm_pixel(-256) == -1);
    puts("PASS walking, sliding, turning around and dashing as in Super Metroid; both ways alike");
}
/* Horizontal speed in the air and in the ball, from the Super Metroid traces. */
static void air_steering(void) {
    MmBody b;
    MmInput r = {.axis = 1}, l = {.axis = -1}, run = {.axis = 1, .run_held = 1};
    MmInput press = {.jump_pressed = 1, .jump_held = 1}, hold = {.jump_held = 1};
    MmInput r_press = {.axis = 1, .jump_pressed = 1, .jump_held = 1}, r_hold = {.axis = 1, .jump_held = 1};
    MmInput l_hold = {.axis = -1, .jump_held = 1}, l_press = {.axis = -1, .jump_pressed = 1, .jump_held = 1};
    MmInput run_press = {.axis = 1, .run_held = 1, .jump_pressed = 1, .jump_held = 1};
    MmInput down_press = {.aim_y = 1, .down_pressed = 1};
    static const int jump_right[] = {192, 320, 320};
    static const int spin_reverse[] = {352, 224, 96, 0, -192, -352};
    /* A normal jump or a fall turns around for 7 ticks: the old way, slowing down, then a wobble. */
    static const int jump_reverse[] = {320, 192, 64, 0, -192, 0, -192, -320, -320};
    static const int fall_reverse[] = {448, 320, 192, 64, 0, -192, 0, -192, -384, -256, -448};
    static const int spin_slide[] = {352, 352, 352};
    static const int turn_jump[] = {320, 192, 64, 0, -192, -352};
    static const int air_turn_rest[] = {192, 64, 0, -192, 0, -192, 0, -192, -320};
    static const int fall[] = {256, 448, 256, 448};
    static const int roll[] = {192, 384, 576, 768, 960, 832, 832};
    int i, ledge;
    reset(); floor_at(20);
    /* Normal jump: steering accelerates to 1.25 and letting go stops at once. */
    mm_body_init(&b, 80, 144, box); mm_tick(&world, &b, idle);
    mm_tick(&world, &b, press);
    for (i = 0; i < 5; ++i) assert(step_dx(&b, hold) == 0);
    expect_dx(&b, r_hold, jump_right, 3);
    assert(step_dx(&b, hold) == 0);
    expect_dx(&b, r_hold, jump_right, 3);
    expect_dx(&b, l_hold, jump_reverse, 9);
    /* Spin from a walk: 1.375 in the air, kept without a direction, reversed through rest. */
    mm_body_init(&b, 80, 144, box); mm_tick(&world, &b, idle);
    for (i = 0; i < 20; ++i) mm_tick(&world, &b, r);
    assert(step_dx(&b, r_press) == MM_SPEED && b.spin_jumping);
    assert(step_dx(&b, r_hold) == MM_SPIN_AIR_SPEED);
    assert(step_dx(&b, hold) == MM_SPIN_AIR_SPEED);
    expect_dx(&b, l_hold, spin_reverse, 6);
    /* Jumping during the slide, with no direction, is a spin at the slide speed, without the extra pixel. */
    mm_body_init(&b, 80, 144, box); mm_tick(&world, &b, idle);
    for (i = 0; i < 30; ++i) mm_tick(&world, &b, r);
    mm_tick(&world, &b, idle); mm_tick(&world, &b, idle);
    assert(step_dx(&b, press) == 448 && b.spin_jumping);
    expect_dx(&b, hold, spin_slide, 3);
    /* Jumping in the middle of a turnaround spins and turns the pressed way (turn_jump in the trace). */
    mm_body_init(&b, 80, 144, box); mm_tick(&world, &b, idle);
    for (i = 0; i < 30; ++i) mm_tick(&world, &b, r);
    for (i = 0; i < 3; ++i) mm_tick(&world, &b, l);
    assert(step_dx(&b, l_press) == turn_jump[0] && b.spin_jumping);
    expect_dx(&b, l_hold, turn_jump + 1, 5);
    /* A standing jump turns around in the air through a 0.75 nudge first (air_turn_rest in the trace). */
    mm_body_init(&b, 80, 144, box); mm_tick(&world, &b, idle);
    mm_tick(&world, &b, press);
    for (i = 0; i < 10; ++i) assert(step_dx(&b, hold) == 0);
    expect_dx(&b, l_hold, air_turn_rest, 9);
    /* A running spin keeps the dash bonus in the air, also without a direction. */
    mm_body_init(&b, 8, 144, box); mm_tick(&world, &b, idle);
    for (i = 0; i < 40; ++i) mm_tick(&world, &b, run);
    mm_tick(&world, &b, run_press);
    assert(step_dx(&b, hold) == MM_SPIN_AIR_SPEED + MM_RUN_EXTRA_MAX);
    /* Landing stops the body: it starts over from rest, even with the direction held. */
    for (i = 0; i < 200 && !b.grounded; ++i) mm_tick(&world, &b, r_hold);
    assert(b.grounded && step_dx(&b, r) == MM_UNIT && step_dx(&b, r) == MM_WALK_ACCEL);
    /* Walking off a ledge falls at 1 and 1.75 px/tick in turn and stops when the direction is let go. */
    reset(); for (i = 0; i < 12; ++i) tiles[20 * 64 + i] = 0;
    mm_body_init(&b, 40, 144, box); mm_tick(&world, &b, idle);
    for (ledge = 0; b.grounded && ledge < 100; ++ledge) mm_tick(&world, &b, r);
    expect_dx(&b, r, fall, 4);
    assert(step_dx(&b, idle) == 0);
    reset(); for (i = 0; i < 12; ++i) tiles[20 * 64 + i] = 0;
    mm_body_init(&b, 40, 144, box); mm_tick(&world, &b, idle);
    for (ledge = 0; b.grounded && ledge < 100; ++ledge) mm_tick(&world, &b, r);
    expect_dx(&b, r, fall, 3);
    expect_dx(&b, l, fall_reverse, 11);
    /* The ball rolls up to 3.25 px/tick and stops when the direction is let go. */
    reset(); floor_at(20);
    mm_body_init(&b, 80, 144, box); mm_tick(&world, &b, idle);
    mm_tick(&world, &b, down_press); mm_tick(&world, &b, idle); mm_tick(&world, &b, down_press);
    assert(b.ball);
    expect_dx(&b, r, roll, 7);
    assert(step_dx(&b, idle) == 0 && step_dx(&b, l) == -MM_AIR_ACCEL);
    puts("PASS air and ball speeds: 1.25 jump, 1.375 spin kept and reversed, 1/1.75 fall, 3.25 roll");
}
static void collisions(void) {
    MmBody b;
    int i;
    reset(); floor_at(20);
    mm_body_init(&b, 80, 20, box);
    for (i = 0; i < 120; ++i) mm_tick(&world, &b, idle);
    assert(b.grounded && mm_pixel(b.y) == 144 && b.vy == 0);
    b.vx = 0; b.vy = 100 * MM_UNIT; mm_move(&world, &b);
    assert(mm_pixel(b.y) == 144);
    for (i = 0; i < 20; ++i) tiles[i * 64 + 15] = 0;
    b.vx = 100 * MM_UNIT; mm_move(&world, &b);
    assert(mm_pixel(b.x) == 112 && b.vx == 0);
    mm_body_init(&b, 128, 144, box); b.vx = -100 * MM_UNIT; mm_move(&world, &b);
    assert(mm_pixel(b.x) == 128);
    mm_body_init(&b, 80, 0, box); b.vy = -100 * MM_UNIT; mm_move(&world, &b);
    assert(mm_pixel(b.y) == 0 && b.vy == 0);
    mm_body_init(&b, 0, 20, box); b.vx = -MM_SPEED; mm_move(&world, &b); assert(b.x == 0);
    mm_body_init(&b, 504, 20, box); b.vx = MM_SPEED; mm_move(&world, &b); assert(b.x == 504 * MM_UNIT);
    assert(mm_tile(&world, -1, 0) == 0 && mm_tile(&world, 64, 32) == 0);
    puts("PASS floors, walls, ceilings, high speed sweeps and map boundaries");
}
static void jump_and_ledge(void) {
    MmBody b; int i;
    MmInput jump = {.jump_pressed = 1, .jump_held = 1}, right = {.axis = 1};
    reset(); floor_at(20);
    mm_body_init(&b, 80, 144, box); mm_tick(&world, &b, idle);
    assert(b.grounded);
    mm_tick(&world, &b, jump); assert(b.jumped && !b.grounded && b.takeoff);
    mm_tick(&world, &b, jump); assert(!b.jumped);
    for (i = 0; i < 100; ++i) mm_tick(&world, &b, idle);
    assert(b.grounded && mm_pixel(b.y) == 144);
    reset(); for (i = 0; i < 12; ++i) tiles[20 * 64 + i] = 0;
    mm_body_init(&b, 80, 144, box); mm_tick(&world, &b, idle);
    for (i = 0; i < 20; ++i) mm_tick(&world, &b, right);
    assert(!b.grounded && b.vy > 0 && mm_pixel(b.y) > 144);
    puts("PASS jump, landing and ledge release");
}
static void slopes(void) {
    MmBody b; int x, y, i;
    MmRect tiny = {0,0,4,8};
    MmInput right = {.axis = 1}, left = {.axis = -1};
    reset();
    /* Ascending staircase of slope tiles, with flat approaches. */
    for (x=0; x<64; ++x) {
        int row = x < 12 ? 24 : x < 20 ? 35-x : 16;
        for (y=row+1; y<32; ++y) tiles[y*64+x]=0;
        tiles[row*64+x] = x>=12 && x<20 ? 2 : 0;
    }
    mm_body_init(&b, 72, 184, tiny); mm_tick(&world,&b,idle);
    for (i=0;i<48;++i) mm_tick(&world,&b,right);
    assert(mm_pixel(b.x)>168 && mm_pixel(b.y)==120 && b.grounded);
    for (i=0;i<64;++i) mm_tick(&world,&b,left);
    assert(mm_pixel(b.x)<80 && mm_pixel(b.y)==184 && b.grounded);
    /* Mirror the entire terrain and traverse the opposite slope type. */
    for (y=0;y<32;++y) for(x=0;x<32;++x) {
        unsigned char a=tiles[y*64+x], z=tiles[y*64+63-x];
        tiles[y*64+x]=z==2?3:z; tiles[y*64+63-x]=a==2?3:a;
    }
    mm_body_init(&b, 436, 184, tiny); mm_tick(&world,&b,idle);
    for(i=0;i<48;++i) mm_tick(&world,&b,left);
    assert(mm_pixel(b.x)<340 && mm_pixel(b.y)==120 && b.grounded);
    for(i=0;i<64;++i) mm_tick(&world,&b,right);
    assert(mm_pixel(b.x)>430 && mm_pixel(b.y)==184 && b.grounded);
    puts("PASS both slope orientations uphill and downhill");
}
/* Jump from every subpixel/tile phase of an ascending 45-degree surface. */
static void slope_spin_takeoff(void) {
    int side, phase, bonus, x, y, t;
    for (side = -1; side <= 1; side += 2) {
        reset();
        for (x = 0; x < 64; ++x) {
            int col = side > 0 ? x : 63 - x;
            int row = col < 12 ? 24 : col < 20 ? 35 - col : 16;
            for (y = row + 1; y < 32; ++y) tiles[y * 64 + x] = 0;
            tiles[row * 64 + x] = col >= 12 && col < 20 ? (side > 0 ? 2 : 3) : 0;
        }
        for (phase = 0; phase < 8 * MM_UNIT; phase += 32) for (bonus = 0; bonus <= MM_RUN_EXTRA_MAX; bonus += MM_RUN_EXTRA_MAX) {
            MmBody b = {0};
            MmInput held = {.axis = side, .jump_held = 1, .run_held = bonus != 0};
            int origin;
            mm_body_init(&b, side > 0 ? 104 : 384, 60, (MmRect){8, 8, 32, 48});
            b.x += phase;
            for (t = 0; t < 100 && !b.grounded; ++t) mm_tick(&world, &b, idle);
            assert(b.grounded);
            b.speed = MM_SPEED; b.run_extra = bonus; b.walking = 1;
            b.facing_left = side < 0; b.vx = side * (b.speed + bonus);
            held.jump_pressed = 1;
            mm_tick(&world, &b, held);
            assert(b.spin_jumping && b.vx * side > 0);
            origin = b.x;
            held.jump_pressed = 0;
            mm_tick(&world, &b, held);
            assert(b.spin_jumping && !b.grounded && b.vy < 0);
            assert((b.x - origin) * side > 0 && b.vx * side > 0);
            assert(b.run_extra == bonus);
            assert(!mm_blocked(&world, &b, mm_pixel(b.x), mm_pixel(b.y)));
        }
    }
    puts("PASS spin takeoff uphill: both slopes, 64 subpixel phases, walking and full dash");
}
/* A door is gone through by pushing into its far-edge strip, never by standing next to it. */
static void doors(void) {
    /* Left-facing door in the east wall of a 2304 px room: rect 2272..2304 x 352..416. */
    MmRect r = mm_door_rect(2272, 352, MM_DOOR_FACING_LEFT);
    MmRect vertical = mm_door_rect(100, 200, MM_DOOR_FACING_UP);
    MmRect body = {2264, 372, 2274, 414};
    assert(r.left == 2272 && r.top == 352 && r.right == 2304 && r.bottom == 416);
    assert(vertical.right - vertical.left == MM_DOOR_LENGTH && vertical.bottom - vertical.top == MM_DOOR_DEPTH);
    assert(!mm_door_touched(body, 2272, 352, MM_DOOR_FACING_LEFT)); /* In the doorway, not at the wall. */
    body.left = 2286; body.right = 2296;
    assert(!mm_door_touched(body, 2272, 352, MM_DOOR_FACING_LEFT)); /* Strip starts at 2296: touching is not enough. */
    body.right = 2297;
    assert(mm_door_touched(body, 2272, 352, MM_DOOR_FACING_LEFT));
    body.left = 2294; body.right = 2304;
    assert(mm_door_touched(body, 2272, 352, MM_DOOR_FACING_LEFT));
    body.top = 416; body.bottom = 458; /* Standing below the door. */
    assert(!mm_door_touched(body, 2272, 352, MM_DOOR_FACING_LEFT));
    body.top = 300; body.bottom = 352; /* Above it: the edges are exclusive. */
    assert(!mm_door_touched(body, 2272, 352, MM_DOOR_FACING_LEFT));
    /* Right-facing door in the west wall: strip 0..8. */
    body = (MmRect){0, 372, 10, 414};
    assert(mm_door_touched(body, 0, 352, MM_DOOR_FACING_RIGHT));
    body = (MmRect){8, 372, 18, 414};
    assert(!mm_door_touched(body, 0, 352, MM_DOOR_FACING_RIGHT));
    /* Up door (horizontal) in a floor: strip is its bottom 8 px; down door: its top 8 px. */
    body = (MmRect){110, 224, 120, 236};
    assert(mm_door_touched(body, 100, 200, MM_DOOR_FACING_UP));
    body = (MmRect){110, 200, 120, 220};
    assert(!mm_door_touched(body, 100, 200, MM_DOOR_FACING_UP));
    assert(mm_door_touched(body, 100, 200, MM_DOOR_FACING_DOWN));
    body = (MmRect){110, 200, 120, 208};
    assert(mm_door_touched(body, 100, 200, MM_DOOR_FACING_DOWN));
    body = (MmRect){164, 200, 170, 208}; /* Past the 64 px length. */
    assert(!mm_door_touched(body, 100, 200, MM_DOOR_FACING_DOWN));
    puts("PASS doors: only the far-edge strip triggers, for all four facings");
}

/* The Crateria room graph as it ships (rooms/world.json through the exporter). */
static void world_map(void) {
    int order[WORLD_NODE_COUNT], i, n;
    const MmWorldNode *site = &world_nodes[WORLD_NODE_91F8];
    assert(WORLD_NODE_COUNT == 38 && mm_world_consistent(world_nodes, WORLD_NODE_COUNT));
    /* Walking from the Landing Site through Crateria and down the first elevator reaches 33 rooms, no repeats. */
    n = mm_world_reach(world_nodes, WORLD_NODE_COUNT, WORLD_NODE_91F8, order, WORLD_NODE_COUNT);
    assert(n == 33 && order[0] == WORLD_NODE_91F8);
    for (i = 0; i < n; ++i) { int j; for (j = 0; j < i; ++j) assert(order[j] != order[i]); }
    /* The other five (Forgotten Highway) hang off the Wrecked Ship and Maridia. */
    assert(mm_world_reach(world_nodes, WORLD_NODE_COUNT, WORLD_NODE_94FD, order, WORLD_NODE_COUNT) == 5);
    assert(mm_world_reach(world_nodes, WORLD_NODE_COUNT, WORLD_NODE_91F8, order, 4) == 4); /* Capacity respected. */
    assert(mm_world_reach(world_nodes, WORLD_NODE_COUNT, -1, order, 4) == 0 && mm_world_reach(world_nodes, WORLD_NODE_COUNT, 0, order, 0) == 0);
    /* Landing Site: nine by five screens, four doors, each answered from the other side. */
    assert(site->id == 0x91F8 && site->screens_w == 9 && site->screens_h == 5 && site->door_count == 4);
    assert(site->doors[3].wall == MM_WALL_RIGHT && site->doors[3].to == WORLD_NODE_93AA &&
           site->doors[3].at_x == 142 && site->doors[3].at_y == 22);
    assert(world_nodes[WORLD_NODE_93AA].doors[site->doors[3].peer].to == WORLD_NODE_91F8);
    /* Catalog rooms: Crateria 1 is the Landing Site, Crateria 2 stands in for room 93AA,
       Crateria 3 is the corridor west of the Landing Site (92B3). */
    assert(mm_world_node_of_room(world_nodes, WORLD_NODE_COUNT, 0) == WORLD_NODE_91F8);
    assert(mm_world_node_of_room(world_nodes, WORLD_NODE_COUNT, 1) == WORLD_NODE_93AA);
    assert(mm_world_node_of_room(world_nodes, WORLD_NODE_COUNT, 2) == WORLD_NODE_92B3);
    assert(mm_world_node_of_room(world_nodes, WORLD_NODE_COUNT, 3) == WORLD_NODE_92FD);
    assert(mm_world_node_of_room(world_nodes, WORLD_NODE_COUNT, 6) == WORLD_NODE_948C);
    assert(mm_world_node_of_room(world_nodes, WORLD_NODE_COUNT, 7) == WORLD_NODE_95FF);
    assert(mm_world_node_of_room(world_nodes, WORLD_NODE_COUNT, 8) == WORLD_NODE_9994);
    assert(mm_world_node_of_room(world_nodes, WORLD_NODE_COUNT, 9) == WORLD_NODE_965B);
    assert(mm_world_node_of_room(world_nodes, WORLD_NODE_COUNT, 10) == WORLD_NODE_96BA);
    assert(mm_world_node_of_room(world_nodes, WORLD_NODE_COUNT, 11) == WORLD_NODE_93D5);
    assert(mm_world_node_of_room(world_nodes, WORLD_NODE_COUNT, 17) == WORLD_NODE_97B5);
    assert(mm_world_node_of_room(world_nodes, WORLD_NODE_COUNT, 18) == WORLD_NODE_9E9F);
    assert(mm_world_node_of_room(world_nodes, WORLD_NODE_COUNT, 19) == WORLD_NODE_9F11);
    assert(mm_world_node_of_room(world_nodes, WORLD_NODE_COUNT, 20) == WORLD_NODE_A107);
    assert(mm_world_node_of_room(world_nodes, WORLD_NODE_COUNT, 21) == MM_NO_NODE);
    assert(mm_world_node_of_room(world_nodes, WORLD_NODE_COUNT, -1) == MM_NO_NODE);
    /* Exits to other regions have a destination region and no room. */
    assert(world_nodes[WORLD_NODE_962A].doors[1].to == MM_NO_NODE && world_nodes[WORLD_NODE_962A].doors[1].leaves_area == MM_AREA_BRINSTAR);
    {   /* A graph whose door is not answered, or answered on the same wall, is refused. */
        MmWorldDoor a[1] = {{MM_WALL_RIGHT, 1, 1, 1, 0, MM_AREA_HERE}}, b[1] = {{MM_WALL_RIGHT, 1, 1, 0, 0, MM_AREA_HERE}};
        MmWorldNode two[2] = {{1, 0, 1, 1, 0, 0, MM_NO_NODE, 1, a}, {2, 0, 1, 1, 0, 0, MM_NO_NODE, 1, b}};
        assert(!mm_world_consistent(two, 2));
        b[0].wall = MM_WALL_LEFT;
        assert(mm_world_consistent(two, 2));
        b[0].peer = 1;
        assert(!mm_world_consistent(two, 2));
    }
    puts("PASS world map: 38 rooms, 33 walkable from the Landing Site, doors answered both ways");
}

/* Etapa 6.6: the cap blocks until the door has opened, and each colour takes its own shot. */
static void door_locks(void) {
    MmRect cap, solids[1];
    MmWorld w = {tiles, rows_64, 64, 32, solids, 1};
    MmDoorLock lock;
    MmBody body;
    int i, steps;
    /* The cap is the half of the door on the room's side, for the four facings. */
    cap = mm_door_cap(2272, 352, MM_DOOR_FACING_LEFT);
    assert(cap.left == 2272 && cap.right == 2288 && cap.top == 352 && cap.bottom == 416);
    cap = mm_door_cap(0, 96, MM_DOOR_FACING_RIGHT);
    assert(cap.left == 16 && cap.right == 32 && cap.top == 96 && cap.bottom == 160);
    cap = mm_door_cap(100, 200, MM_DOOR_FACING_UP);
    assert(cap.left == 100 && cap.right == 164 && cap.top == 200 && cap.bottom == 216);
    cap = mm_door_cap(100, 200, MM_DOOR_FACING_DOWN);
    assert(cap.top == 216 && cap.bottom == 232);
    /* Blue: any shot, then the opening plays and only afterwards the cap lets go. */
    mm_lock_init(&lock, 0);
    assert(mm_lock_solid(&lock) && mm_lock_frame(&lock) == 0);
    assert(mm_lock_hit(&lock, MM_LOCK_BLUE, MM_SHOT_BEAM) && lock.state == MM_DOOR_OPENING);
    assert(!mm_lock_hit(&lock, MM_LOCK_BLUE, MM_SHOT_BEAM)); /* Already opening. */
    for (i = 0; i < MM_DOOR_OPEN_TICKS - 1; ++i) { mm_lock_tick(&lock); assert(mm_lock_solid(&lock)); }
    assert(mm_lock_frame(&lock) == MM_DOOR_STEPS && MM_DOOR_OPEN_TICKS == 18);
    mm_lock_tick(&lock);
    assert(!mm_lock_solid(&lock) && mm_lock_frame(&lock) == MM_DOOR_FRAMES && lock.state == MM_DOOR_OPEN);
    mm_lock_init(&lock, 1);
    assert(!mm_lock_solid(&lock));
    lock.state = MM_DOOR_CLOSING;
    for (i = 0; i < MM_DOOR_OPEN_TICKS; ++i) {
        assert(mm_lock_solid(&lock) && mm_lock_frame(&lock) == MM_DOOR_STEPS - i / MM_DOOR_STEP_TICKS);
        assert(!mm_lock_hit(&lock, MM_LOCK_BLUE, MM_SHOT_BEAM));
        mm_lock_tick(&lock);
    }
    assert(mm_lock_frame(&lock) == 0 && mm_lock_hit(&lock, MM_LOCK_BLUE, MM_SHOT_BEAM));
    /* Red: five missiles or one super, never the beam. Green: a super only. */
    mm_lock_init(&lock, 0);
    assert(!mm_lock_hit(&lock, MM_LOCK_RED, MM_SHOT_BEAM) && lock.hits == 0);
    for (i = 1; i < MM_RED_DOOR_HITS; ++i) assert(!mm_lock_hit(&lock, MM_LOCK_RED, MM_SHOT_MISSILE) && lock.state == MM_DOOR_CLOSED);
    assert(mm_lock_flashes(&lock)); /* Three times blue, 3 ticks each, before it settles. */
    for (i = steps = 0; i < MM_DOOR_FLASH_TICKS + 5; ++i) { steps += mm_lock_flashes(&lock); mm_lock_tick(&lock); }
    assert(steps == 9 && lock.state == MM_DOOR_CLOSED && lock.hits == MM_RED_DOOR_HITS - 1);
    assert(mm_lock_hit(&lock, MM_LOCK_RED, MM_SHOT_MISSILE) && !mm_lock_flashes(&lock));
    mm_lock_init(&lock, 0);
    assert(mm_lock_hit(&lock, MM_LOCK_RED, MM_SHOT_SUPER));
    mm_lock_init(&lock, 0);
    assert(!mm_lock_hit(&lock, MM_LOCK_GREEN, MM_SHOT_BEAM) && !mm_lock_hit(&lock, MM_LOCK_GREEN, MM_SHOT_MISSILE));
    assert(mm_lock_hit(&lock, MM_LOCK_GREEN, MM_SHOT_SUPER));
    /* A beam that stopped on a cap finds its door by the impact point; an open door no longer catches it. */
    {
        MmDoorLock locks[2];
        MmRect caps[2] = {{100, 100, 116, 164}, {200, 100, 216, 164}};
        mm_lock_init(&locks[0], 0); mm_lock_init(&locks[1], 0);
        assert(mm_lock_at(locks, caps, 2, 100, 100) == 0 && mm_lock_at(locks, caps, 2, 115, 163) == 0);
        assert(mm_lock_at(locks, caps, 2, 210, 130) == 1);
        assert(mm_lock_at(locks, caps, 2, 190, 130) == -1 && mm_lock_at(locks, caps, 2, 116, 130) == -1);
        assert(mm_lock_at(locks, caps, 2, 110, 99) == -1 && mm_lock_at(locks, caps, 2, 110, 164) == -1);
        mm_lock_init(&locks[0], 1);
        assert(mm_lock_at(locks, caps, 2, 110, 130) == -1);
        assert(mm_lock_at(locks, caps, 1, 210, 130) == -1);
        /* A beam stops with its box on the cap's near edge, so the impact centre is outside it. */
        mm_lock_init(&locks[0], 0);
        assert(mm_lock_shot(locks, caps, 2, (MmRect){114, 130, 118, 134}) == 0);
        assert(mm_lock_shot(locks, caps, 2, (MmRect){197, 130, 201, 134}) == 1);
        assert(mm_lock_shot(locks, caps, 2, (MmRect){116, 130, 120, 134}) == -1);
        assert(mm_lock_shot(locks, caps, 2, (MmRect){190, 130, 194, 134}) == -1);
        assert(mm_lock_shot(locks, caps, 2, (MmRect){110, 96, 114, 100}) == -1);
        mm_lock_init(&locks[0], 1);
        assert(mm_lock_shot(locks, caps, 2, (MmRect){114, 130, 118, 134}) == -1);
    }
    /* Samus walking right on a floor stops at a closed cap and goes on once it is not a solid. */
    reset(); floor_at(20);
    solids[0] = (MmRect){200, 100, 216, 164};
    mm_samus_init(&body, 100, 100 - mm_samus_boxes[MM_BOX_STAND].top + 0);
    body.y = (20 * MM_TILE - mm_samus_boxes[MM_BOX_STAND].bottom) * MM_UNIT;
    body.grounded = 1;
    {   MmInput right = {0}; right.axis = 1; steps = 0;
        while (steps++ < 200) mm_tick(&w, &body, right);
        assert(mm_pixel(body.x) + body.hitbox.right <= 200 && mm_pixel(body.x) + body.hitbox.right >= 198);
        w.solid_count = 0; /* The door is open. */
        for (steps = 0; steps < 60; ++steps) mm_tick(&w, &body, right);
        assert(mm_pixel(body.x) + body.hitbox.right > 216);
    }
    /* A beam is stopped by a closed cap exactly like by a wall. */
    {   MmRect probe = {198, 120, 202, 124};
        w.solid_count = 1;
        assert(mm_rect_blocked(&w, probe));
        assert(!mm_rect_blocked(&w, (MmRect){190, 120, 198, 124}));
        w.solid_count = 0;
        assert(!mm_rect_blocked(&w, probe));
    }
    puts("PASS door locks: cap blocks until open; blue/red/green take the right shots; shots find their cap");
}

static void camera_and_input(void) {
    MmRect r = {0, 0, 2304, 1248}, small = {0,0,128,128};
    MmCameraZone zone = {{0,960,608,1248},{0,1024,768,1248}};
    MmCamera c; MmInputState s = {0}; MmInput in;
    int x,y;
    assert(!mm_shaft_open(0, 384, 208));
    assert(!mm_shaft_open(0, 384, 240));
    assert(mm_shaft_open(0, 368, 241));
    assert(!mm_shaft_open(0, 400, 241));
    assert(mm_shaft_open(1, 384, 209));
    assert(!mm_shaft_open(1, 384, 208));
    assert(!mm_shaft_open(1, 710, 160));
    assert(mm_shaft_open(0, 384, 720));
    for(x=-100;x<2500;x+=17) for(y=-100;y<1400;y+=19) {
        c=mm_camera(x,y,256,224,r);
        assert(c.x>=0 && c.y>=0 && c.x+256<=2304 && c.y+224<=1248);
    }
    c=mm_camera(0,0,256,224,small); assert(c.x==0 && c.y==0);
    r=mm_camera_bounds(100,1100,r,&zone,1);
    c=mm_camera(100,1030,256,224,r); assert(c.y==1024);
    /* Limits that change slide the view; a Samus put somewhere else takes it along at once. */
    { MmCamera a = {712, 90}, b = {768, 95}; int n;
      for (n = 0; a.x != b.x; ++n) { a = mm_camera_ease(a, b); assert(a.y == 95 && a.x <= b.x); }
      assert(n == 7 && mm_camera_ease(b, (MmCamera){712, 95}).x == 760 && mm_camera_ease(b, (MmCamera){500, 95}).x == 500);
      /* The same up and down: the screens of the left doors of the Landing Site are 176 px from where she comes in. */
      a = (MmCamera){200, 848}; b = (MmCamera){200, 1024};
      for (n = 0; a.y != b.y; ++n) { a = mm_camera_ease(a, b); assert(a.x == 200 && a.y <= b.y); }
      assert(n == 22 && mm_camera_ease(b, (MmCamera){200, 848}).y == 1016); }
    in=mm_input(&s,7,1,2,4); assert(in.axis==0 && in.jump_pressed);
    in=mm_input(&s,6,1,2,4); assert(in.axis==1 && !in.jump_pressed);
    in=mm_input(&s,1,1,2,4); assert(in.axis==-1 && !in.jump_pressed);
    in=mm_input(&s,4,1,2,4); assert(in.jump_pressed);
    puts("PASS camera bounds, rooms, undersized maps and input edges");
}
static void real_levels(void) {
    MmWorld maps[2] = {{&real_map_1[0][0], rows_288, 288,156,0,0},{&real_map_2[0][0], rows_64, 64,32,0,0}};
    int starts[2][2] = {{256,1176},{40,112}};
    MmRect hitbox = {8,8,32,48};
    unsigned int seed = 12345;
    int profile, level, frame;
    for (profile = 0; profile < 2; ++profile) for (level=0;level<2;++level) {
        MmBody b;
        if (profile) mm_samus_init(&b, starts[level][0], starts[level][1]);
        else mm_body_init(&b,starts[level][0],starts[level][1],hitbox);
        assert(!mm_blocked(&maps[level],&b,mm_pixel(b.x),mm_pixel(b.y)));
        for(frame=0;frame<20000;++frame) {
            MmInput input = {0};
            seed=seed*1664525u+1013904223u;
            input.axis=(frame/180)%3-1;
            input.jump_pressed=(seed%71)==0;
            if (profile) {
                input.jump_pressed = frame % 127 == 0;
                input.jump_held = frame % 127 < 50;
                input.down_pressed = frame % 233 == 0 || frame % 233 == 6;
                input.aim_y = input.down_pressed ? 1 : 0;
                input.up_pressed = frame % 233 == 80 || frame % 233 == 100;
                input.shoot_pressed = input.shoot_held = frame % 109 == 0;
            }
            mm_tick(&maps[level],&b,input);
            assert(!mm_blocked(&maps[level],&b,mm_pixel(b.x),mm_pixel(b.y)));
            assert(mm_pixel(b.x) + b.hitbox.left >= 0 && mm_pixel(b.y) + b.hitbox.top >= 0);
            assert(mm_pixel(b.x) + b.hitbox.right <= maps[level].columns*8);
            assert(mm_pixel(b.y) + b.hitbox.bottom <= maps[level].rows*8);
        }
    }
    puts("PASS 80000 simulation ticks on actual Crateria maps: generic and production Samus profiles");
}
/* Ticks with the given input, appending each state change to log ("STAND WALK"). */
static void run_states(MmBody *b, char *log, MmInput input, int ticks) {
    int i;
    for (i = 0; i < ticks; ++i) {
        MmState before = b->state;
        mm_tick(&world, b, input);
        if (b->state != before) { strcat(log, " "); strcat(log, mm_state_name(b->state)); }
    }
}
static void states(void) {
    MmBody b;
    char log[256] = "STAND";
    MmInput right = {.axis = 1}, down = {.aim_y = 1};
    MmInput jump = {.jump_pressed = 1, .jump_held = 1};
    MmInput spin = {.axis = 1, .jump_pressed = 1, .jump_held = 1};
    MmInput down_press = {.aim_y = 1, .down_pressed = 1, .jump_held = 1}, up_press = {.up_pressed = 1};
    MmInput hold = {.jump_held = 1}, spin_hold = {.axis = 1, .jump_held = 1};
    reset(); floor_at(20);
    mm_body_init(&b, 80, 144, box);
    run_states(&b, log, idle, 1);
    run_states(&b, log, right, 20);
    run_states(&b, log, idle, 10);
    run_states(&b, log, jump, 1);
    run_states(&b, log, hold, 20);
    run_states(&b, log, idle, 100);
    run_states(&b, log, right, 10);
    run_states(&b, log, spin, 1);
    run_states(&b, log, spin_hold, 20);
    run_states(&b, log, idle, 100);
    run_states(&b, log, down, 30);
    run_states(&b, log, idle, 2);
    run_states(&b, log, jump, 1);
    run_states(&b, log, hold, 4);
    run_states(&b, log, down_press, 1);
    run_states(&b, log, hold, 3);
    run_states(&b, log, down_press, 1);
    run_states(&b, log, down, 100);
    run_states(&b, log, up_press, 1);
    assert(strcmp(log, "STAND WALK STAND JUMP FALL STAND WALK SPIN WALK STAND CROUCH JUMP BALL CROUCH") == 0);
    printf("PASS state transitions: %s\n", log);
}
/* Measures a standing jump and a running jump; bounds follow docs/FISICA.md. */
static void physics(void) {
    MmBody b;
    MmInput jump = {.jump_pressed = 1, .jump_held = 1}, right = {.axis = 1};
    MmInput right_jump = {.axis = 1, .jump_pressed = 1, .jump_held = 1};
    MmInput hold = {.jump_held = 1}, right_hold = {.axis = 1, .jump_held = 1};
    int ground, apex, air, max_fall, height, range, x0;
    reset(); floor_at(20);
    mm_body_init(&b, 80, 144, box); mm_tick(&world, &b, idle);
    ground = b.y;
    mm_tick(&world, &b, jump); air = 1; apex = b.y; max_fall = 0;
    while (!b.grounded && air < 300) {
        mm_tick(&world, &b, hold); air += !b.grounded;
        if (b.y < apex) apex = b.y;
        if (b.vy > max_fall) max_fall = b.vy;
    }
    height = (ground - apex) / MM_UNIT;
    /* Super Metroid, measured in the original: 111.09 px high and 92 frames off the ground. */
    assert(height == 111);
    assert(air == 92);
    /* A jump lands before its fall reaches the cap; a long drop reaches 5.03 px/tick and stays. */
    assert(max_fall < MM_MAX_FALL);
    reset(); floor_at(31);
    mm_body_init(&b, 80, 0, box); max_fall = 0;
    while (!b.grounded) { mm_tick(&world, &b, idle); if (b.vy > max_fall) max_fall = b.vy; }
    assert(max_fall == MM_MAX_FALL + 8);
    /* Super Metroid: a jump from rest with the direction pressed on the same tick is a standing jump.
       It holds still for the 2 takeoff ticks, then moves 0.75 px and 1.25 px a tick for 90 more
       ticks, the landing tick included. */
    reset(); floor_at(20);
    mm_body_init(&b, 80, 144, box); mm_tick(&world, &b, idle);
    x0 = b.x;
    mm_tick(&world, &b, right_jump);
    assert(!b.spin_jumping && b.x == x0);
    while (!b.grounded) mm_tick(&world, &b, right_hold);
    assert(b.x - x0 == MM_AIR_ACCEL + 90 * MM_JUMP_AIR_SPEED);
    /* A spin after 10 ticks of walking: 1.875 px on the takeoff tick, then 1.375 for 91 ticks. */
    mm_body_init(&b, 80, 144, box); mm_tick(&world, &b, idle);
    for (air = 0; air < 10; ++air) mm_tick(&world, &b, right);
    x0 = b.x;
    mm_tick(&world, &b, right_jump); air = 1;
    assert(b.spin_jumping && b.x - x0 == 10 * MM_WALK_ACCEL);
    while (!b.grounded && air < 300) { mm_tick(&world, &b, right_hold); ++air; }
    assert(air == 92 && b.x - x0 == 10 * MM_WALK_ACCEL + 91 * MM_SPIN_AIR_SPEED);
    range = (b.x - x0) / MM_UNIT;
    printf("PASS jump measured: apex %d px, airtime %d ticks, spin range %d px, fall cap %d px/tick\n",
           height, air, range, max_fall / MM_UNIT);
}
/* Height of a jump whose jump button is held for the first hold_ticks ticks. */
static int jump_height(int hold_ticks) {
    MmBody b;
    MmInput press = {.jump_pressed = 1, .jump_held = 1}, held = {.jump_held = 1};
    int ground, apex, t;
    reset(); floor_at(20);
    mm_body_init(&b, 80, 144, box); mm_tick(&world, &b, idle);
    ground = b.y;
    mm_tick(&world, &b, press); apex = b.y;
    for (t = 1; t < 300 && !b.grounded; ++t) {
        mm_tick(&world, &b, t < hold_ticks ? held : idle);
        if (b.y < apex) apex = b.y;
    }
    return (ground - apex) / MM_UNIT;
}
static void variable_jump(void) {
    /* Measured in Super Metroid: letting go within 2 frames stays on the ground, holding 3 rises
       4.9 px and holding 10 rises 35.9 px; the speed drops to 0 the moment the button is let go. */
    assert(jump_height(1) == 0 && jump_height(2) == 0);
    assert(jump_height(3) == 4 && jump_height(10) == 35 && jump_height(30) == 95);
    assert(jump_height(300) == 111);
    puts("PASS variable jump: 0, 4, 35, 95 and 111 px for 2, 3, 10, 30 and all ticks held");
}
/* As in Super Metroid, there is no jump once the body has left the ledge, not even on the next tick. */
static void ledge_jump(void) {
    MmBody a;
    MmInput press = {.jump_pressed = 1, .jump_held = 1}, right = {.axis = 1};
    int i;
    reset();
    for (i = 0; i < 12; ++i) tiles[20 * 64 + i] = 0;
    mm_body_init(&a, 80, 144, box); mm_tick(&world, &a, idle);
    for (i = 0; a.grounded && i < 100; ++i) mm_tick(&world, &a, right);
    assert(!a.grounded);
    mm_tick(&world, &a, press);
    assert(!a.jumped && !a.takeoff && a.vy > 0);
    puts("PASS no jump after leaving a ledge");
}
/* Walks dir for ticks, counting grounded stops and airborne frames over solid ground. A turnaround
   and a landing stop the body on purpose, so they are not stalls. */
static void sweep_walk(const MmWorld *cw, MmBody *b, int dir, int ticks, int *stalls, int *floats) {
    MmInput in = {0};
    int t, was_grounded, since_landing = 99;
    in.axis = dir;
    for (t = 0; t < ticks; ++t) {
        was_grounded = b->grounded;
        mm_tick(cw, b, in);
        since_landing = b->grounded ? since_landing + 1 : 0;
        if (t >= MM_TURN_TICKS && was_grounded && since_landing > 2 && !b->turn && b->grounded && b->vx == 0 &&
            !mm_blocked(cw, b, mm_pixel(b->x) + dir, mm_pixel(b->y) - 1)) ++*stalls;
        if (!b->grounded && mm_blocked(cw, b, mm_pixel(b->x), mm_pixel(b->y) + 1)) ++*floats;
    }
}
/* Every 45-degree surface of Crateria 1 that the standing hitbox can reach. */
static void slope_sweep(void) {
    MmWorld crateria = {&real_map_1[0][0], rows_288, 288, 156, 0, 0};
    MmRect hitbox = {8, 8, 32, 48};
    int c, r, walked = 0, too_narrow = 0, stalls = 0, floats = 0;
    for (c = 0; c < crateria.columns; ++c) {
        int top = -1;
        for (r = 1; r < crateria.rows && top < 0; ++r)
            if ((real_map_1[r][c] == 2 || real_map_1[r][c] == 3) && real_map_1[r - 1][c] == 1) top = r;
        if (top < 0) continue;
        {
            MmBody b = {0};
            int x = c * MM_TILE - 12, y, t, placed = 0;
            /* Start in the air pocket above the slope, then drop onto it. */
            for (y = top * MM_TILE - 48; y >= 0 && !placed; y -= 4) {
                mm_body_init(&b, x, y, hitbox);
                placed = !mm_blocked(&crateria, &b, x, y);
            }
            for (t = 0; placed && t < 3000 && !b.grounded; ++t) mm_tick(&crateria, &b, (MmInput){0});
            if (!placed || !b.grounded) { ++too_narrow; continue; }
            ++walked;
            sweep_walk(&crateria, &b, 1, 48, &stalls, &floats);
            sweep_walk(&crateria, &b, -1, 96, &stalls, &floats);
            sweep_walk(&crateria, &b, 1, 48, &stalls, &floats);
        }
    }
    assert(walked >= 70 && stalls == 0 && floats == 0);
    printf("PASS 45-degree slopes of Crateria 1: %d surfaces walked both ways, %d too narrow for the hitbox\n",
           walked, too_narrow);
}

static void samus_slope_sweep(void) {
    MmWorld crateria = {&real_map_1[0][0], rows_288, 288, 156, 0, 0};
    int c, r, walked = 0, stalls = 0, floats = 0;
    for (c = 0; c < crateria.columns; ++c) {
        int top = -1;
        for (r = 1; r < crateria.rows && top < 0; ++r)
            if ((real_map_1[r][c] == 2 || real_map_1[r][c] == 3) && real_map_1[r - 1][c] == 1) top = r;
        if (top >= 0) {
            MmBody b = {0};
            int x = c * MM_TILE - 16, y, t, placed = 0;
            for (y = top * MM_TILE - 48; y >= 0 && !placed; y -= 4) {
                mm_samus_init(&b, x, y);
                placed = !mm_blocked(&crateria, &b, x, y);
            }
            for (t = 0; placed && t < 3000 && !b.grounded; ++t) mm_tick(&crateria, &b, idle);
            if (!placed || !b.grounded) continue;
            ++walked;
            sweep_walk(&crateria, &b, 1, 48, &stalls, &floats);
            sweep_walk(&crateria, &b, -1, 96, &stalls, &floats);
            sweep_walk(&crateria, &b, 1, 48, &stalls, &floats);
            assert(!mm_blocked(&crateria, &b, mm_pixel(b.x), mm_pixel(b.y)));
        }
    }
    assert(walked >= 70 && !stalls && !floats);
    printf("PASS production Samus slope sweep: %d surfaces, no stalls or floating\n", walked);
}
/* The ramps of the Landing Site against the original (walk_right and run_left in tests/reference/super_metroid): where
   the middle of the body starts and ends, at full speed. Slowed ticks in the wrong place would change the end. */
static void ramps_as_original(void) {
    static const struct { int from, feet, side, to, ticks, run; } legs[] = {
        {302988, 1083, 1, 320764, 28, 0}, {337340, 1179, 1, 432556, 137, 0},
        {217188, 1179, -1, 170372, 39, MM_RUN_EXTRA_MAX}, {201988, 1211, -1, 111092, 76, MM_RUN_EXTRA_MAX},
        {113524, 1195, -1, 31140, 70, MM_RUN_EXTRA_MAX},
    };
    MmWorld landing = {&real_map_1[0][0], rows_288, 288, 156, 0, 0};
    unsigned i;
    int t;
    for (i = 0; i < sizeof legs / sizeof *legs; ++i) {
        MmBody b = {0};
        MmInput held = {.axis = legs[i].side, .run_held = legs[i].run != 0};
        int x = mm_pixel(legs[i].from) - 20, y = legs[i].feet - 28;
        do mm_samus_init(&b, x, y); while (mm_blocked(&landing, &b, x, y--));
        for (t = 0; t < 200 && !b.grounded; ++t) mm_tick(&landing, &b, idle);
        assert(b.grounded);
        b.x = legs[i].from - 20 * MM_UNIT;
        b.speed = MM_SPEED; b.walking = 1; b.run_extra = legs[i].run; b.facing_left = legs[i].side < 0;
        b.vx = legs[i].side * (b.speed + b.run_extra);
        for (t = 0; t < legs[i].ticks; ++t) {
            mm_tick(&landing, &b, held);
            assert(b.vx == legs[i].side * (MM_SPEED + legs[i].run)); /* The ramp takes nothing from the speed. */
        }
        /* The fixture has 1/256 px, the original 1/65536. */
        assert(b.x + 20 * MM_UNIT >= legs[i].to - 1 && b.x + 20 * MM_UNIT <= legs[i].to + 1);
    }
    puts("PASS ramps: 5 stretches of the Landing Site end where the original does");
}
/* A ball crosses a 2-tile tunnel and cannot un-morph inside it. Crouch under a 3-tile ceiling holds. */
static void tunnels(void) {
    MmBody b;
    MmRect real = {8, 8, 32, 48};
    MmInput idle_in = {0}, jump = {.jump_pressed = 1, .jump_held = 1}, right = {.axis = 1};
    MmInput down_press = {.aim_y = 1, .down_pressed = 1}, up_press = {.up_pressed = 1};
    int x, y, i, stuck = 0;
    reset(); floor_at(20);
    for (y = 0; y <= 17; ++y) for (x = 20; x <= 40; ++x) tiles[y * 64 + x] = 0;
    mm_body_init(&b, 40, 112, real);
    mm_tick(&world, &b, idle_in);
    assert(b.grounded);
    mm_tick(&world, &b, jump);
    mm_tick(&world, &b, down_press); mm_tick(&world, &b, idle_in); mm_tick(&world, &b, down_press);
    assert(b.ball && b.state == MM_STATE_BALL);
    for (i = 0; i < 80; ++i) mm_tick(&world, &b, idle_in);
    assert(b.grounded && b.ball);
    for (i = 0; i < 60; ++i) { mm_tick(&world, &b, right); if (!b.vx) ++stuck; }
    assert(stuck == 0 && mm_pixel(b.x) >= 160 && mm_pixel(b.x) < 320);
    mm_tick(&world, &b, up_press);
    assert(b.ball);
    for (i = 0; i < 60; ++i) { mm_tick(&world, &b, right); if (!b.vx) ++stuck; }
    assert(stuck == 0 && mm_pixel(b.x) > 330);
    mm_tick(&world, &b, up_press);
    assert(!b.ball && b.state == MM_STATE_CROUCH);
    for (i = 0; i < MM_UNMORPH_TICKS; ++i) mm_tick(&world, &b, idle_in);
    mm_tick(&world, &b, up_press);
    assert(b.state == MM_STATE_STAND);
    reset(); floor_at(20);
    for (y = 0; y <= 16; ++y) for (x = 20; x <= 40; ++x) tiles[y * 64 + x] = 0;
    mm_body_init(&b, 200, 112, real);
    b.grounded = 1; b.crouching = 1;
    for (i = 0; i < 11; ++i) mm_tick(&world, &b, idle_in);
    assert(b.crouching && b.hitbox.top == 24 && b.hitbox.bottom == 48 && b.state == MM_STATE_CROUCH);
    puts("PASS ball through a 2-tile tunnel; no standing up or un-morphing under the ceiling");
}
/* Climbs a 40 px shaft by alternating wall jumps: the body must rise from y 112 to 8. Each kick
   presses away from the wall it touches; the first jump spins because the body walks before it. */
static void wall_climb(void) {
    MmBody b;
    MmRect real = {8, 8, 32, 48};
    int i, y, side = -1, wall_jumps = 0;
    reset(); floor_at(20);
    for (y = 0; y < 20; ++y) { tiles[y * 64 + 12] = 0; tiles[y * 64 + 18] = 0; }
    mm_body_init(&b, 104, 112, real);
    for (i = 0; i < 400 && mm_pixel(b.y) > 8; ++i) {
        MmInput in = {0};
        int left = mm_blocked(&world, &b, mm_pixel(b.x) - 1, mm_pixel(b.y));
        int right = mm_blocked(&world, &b, mm_pixel(b.x) + 1, mm_pixel(b.y));
        in.jump_held = 1;
        if (b.grounded) { in.axis = side; in.jump_pressed = b.vx != 0; }
        else if (left && !b.jumped) { in.axis = 1; in.jump_pressed = 1; side = 1; }
        else if (right && !b.jumped) { in.axis = -1; in.jump_pressed = 1; side = -1; }
        else in.axis = side;
        mm_tick(&world, &b, in);
        if (in.jump_pressed && b.jumped && b.pose == MM_POSE_WALL_KICK) ++wall_jumps;
    }
    assert(mm_pixel(b.y) <= 8 && wall_jumps >= 2);
    printf("PASS wall jumps: %d kicks climbed the 40 px shaft to y %d\n", wall_jumps, mm_pixel(b.y));
}
static const char *pose_name(MmPose pose) {
    static const char *const names[] = {"GROUND", "TAKEOFF", "JUMP_UP", "FALL", "SPIN", "WALL_KICK", "LAND", "SPIN_LAND",
                                        "CROUCH_DOWN", "CROUCH", "STAND_UP", "MORPH", "BALL", "UNMORPH"};
    return names[pose];
}
/* Ticks with the given input, appending each pose change to log ("GROUND TAKEOFF"). */
static void run_poses(MmBody *b, char *log, MmInput input, int ticks) {
    int i;
    for (i = 0; i < ticks; ++i) {
        MmPose before = b->pose;
        mm_tick(&world, b, input);
        if (b->pose != before) { strcat(log, " "); strcat(log, pose_name(b->pose)); }
    }
}
/* Ticks the pose stays on screen, counting the tick that set it. Input is held for all of them. */
static int hold_ticks(MmBody *b, MmInput input, MmPose pose) {
    int n = 0;
    while (b->pose == pose && n < 1000) { mm_tick(&world, b, input); ++n; }
    return n;
}
/* Standing jump, spin jump, wall kick and a standing landing that ends when walking starts.
   The spin sound is only for the jumps that spin: a standing jump is silent. */
static void poses(void) {
    MmBody b;
    char log[256];
    MmInput jump = {.jump_pressed = 1, .jump_held = 1}, held = {.jump_held = 1};
    MmInput right = {.axis = 1}, right_jump = {.axis = 1, .jump_pressed = 1, .jump_held = 1};
    MmInput right_held = {.axis = 1, .jump_held = 1};
    int i;
    reset(); floor_at(20);
    mm_body_init(&b, 80, 144, box);
    strcpy(log, "GROUND");
    run_poses(&b, log, idle, 1);
    run_poses(&b, log, jump, 1);
    assert(b.jumped && !b.spin_jumping);
    run_poses(&b, log, held, 200);
    assert(strcmp(log, "GROUND TAKEOFF JUMP_UP FALL LAND GROUND") == 0);
    mm_body_init(&b, 80, 144, box); mm_tick(&world, &b, idle);
    mm_tick(&world, &b, jump);
    assert(hold_ticks(&b, held, MM_POSE_TAKEOFF) == MM_TAKEOFF_TICKS);
    while (!b.grounded) mm_tick(&world, &b, held);
    assert(b.pose == MM_POSE_LAND && hold_ticks(&b, idle, MM_POSE_LAND) == 7);

    reset(); floor_at(20);
    mm_body_init(&b, 80, 144, box);
    strcpy(log, "GROUND");
    run_poses(&b, log, idle, 1);
    run_poses(&b, log, right, 10);
    run_poses(&b, log, right_jump, 1);
    assert(b.jumped && b.spin_jumping);
    run_poses(&b, log, right_held, 200);
    assert(strcmp(log, "GROUND SPIN SPIN_LAND GROUND") == 0);

    /* A spin jump into a wall at x 96, then a kick pressing away from it (left). */
    reset(); floor_at(20);
    for (i = 0; i < 20; ++i) tiles[i * 64 + 12] = 0;
    mm_body_init(&b, 72, 144, box);
    strcpy(log, "GROUND");
    run_poses(&b, log, idle, 1);
    run_poses(&b, log, right, 1);
    run_poses(&b, log, right_jump, 1);
    run_poses(&b, log, right_held, 12);
    assert(!b.grounded && mm_pixel(b.x) == 88);
    run_poses(&b, log, (MmInput){.axis = -1, .jump_pressed = 1, .jump_held = 1}, 1);
    assert(b.jumped && b.spin_jumping && b.pose == MM_POSE_WALL_KICK && b.vx == 0);
    run_poses(&b, log, idle, 200);
    assert(strcmp(log, "GROUND SPIN WALL_KICK SPIN_LAND GROUND") == 0);

    reset(); floor_at(20);
    mm_body_init(&b, 80, 144, box);
    strcpy(log, "GROUND");
    run_poses(&b, log, idle, 1);
    run_poses(&b, log, jump, 1);
    run_poses(&b, log, held, 40);
    run_poses(&b, log, right_held, 100);
    assert(strcmp(log, "GROUND TAKEOFF JUMP_UP FALL GROUND") == 0);
    puts("PASS poses: standing jump, spin jump, wall kick, landings and hold durations; spin sound only when spinning");
}
/* Crouch: the crouch-down frame, the crouched loop, then the stand-up frame. Walking out of a
   crouch ends the stand-up at once, as a standing landing does. */
static void crouch_poses(void) {
    MmBody b;
    char log[256];
    MmRect real = {8, 8, 32, 48};
    MmInput down = {.aim_y = 1}, up = {.aim_y = -1, .up_pressed = 1}, right = {.axis = 1}, idle_in = {0};
    /* The standing box is 48 px tall: y 112 puts its feet on the floor at y 160. */
    reset(); floor_at(20);
    mm_body_init(&b, 80, 112, real);
    strcpy(log, "GROUND");
    run_poses(&b, log, idle_in, 1);
    run_poses(&b, log, down, 20);
    run_poses(&b, log, idle_in, 20);
    assert(b.crouching);
    run_poses(&b, log, up, 1);
    run_poses(&b, log, idle_in, 20);
    assert(strcmp(log, "GROUND CROUCH_DOWN CROUCH STAND_UP GROUND") == 0);
    mm_body_init(&b, 80, 112, real); mm_tick(&world, &b, idle_in);
    mm_tick(&world, &b, down);
    assert(b.pose == MM_POSE_CROUCH_DOWN && hold_ticks(&b, down, MM_POSE_CROUCH_DOWN) == MM_CROUCH_DOWN_TICKS);
    assert(b.pose == MM_POSE_CROUCH);
    mm_tick(&world, &b, up);
    assert(b.pose == MM_POSE_STAND_UP && hold_ticks(&b, idle_in, MM_POSE_STAND_UP) == MM_STAND_UP_TICKS);
    mm_body_init(&b, 80, 112, real); mm_tick(&world, &b, idle_in);
    strcpy(log, "GROUND");
    run_poses(&b, log, down, 20);
    run_poses(&b, log, right, 20);
    assert(strcmp(log, "GROUND CROUCH_DOWN CROUCH GROUND") == 0);
    puts("PASS crouch: crouch-down, crouched loop and stand-up hold their frames; walking out ends the stand-up");
}
/* Both taps and long holds keep the crouch. Up, a direction or a jump ends it. */
static void crouch_tap(void) {
    MmBody b;
    MmRect real = {8, 8, 32, 48};
    MmInput down_press = {.aim_y = 1, .down_pressed = 1}, down_held = {.aim_y = 1}, idle_in = {0};
    MmInput up_press = {.aim_y = -1, .up_pressed = 1}, right = {.axis = 1};
    MmInput jump = {.jump_pressed = 1, .jump_held = 1}, aim_down = {.aim_y = 1, .shoot_held = 1};
    int t;
    reset(); floor_at(20);
    mm_body_init(&b, 80, 112, real); mm_tick(&world, &b, idle_in);
    mm_tick(&world, &b, down_press);
    for (t = 1; t < 12; ++t) mm_tick(&world, &b, down_held);
    mm_tick(&world, &b, idle_in);
    assert(b.crouching && b.crouch_latch && b.hitbox.top == 24 && b.state == MM_STATE_CROUCH);
    for (t = 0; t < 60; ++t) { mm_tick(&world, &b, idle_in); assert(b.crouching); }
    mm_tick(&world, &b, up_press);
    assert(!b.crouching && !b.crouch_latch && b.state == MM_STATE_STAND);

    mm_body_init(&b, 80, 112, real); mm_tick(&world, &b, idle_in);
    mm_tick(&world, &b, down_press);
    for (t = 1; t <= 60; ++t) mm_tick(&world, &b, down_held);
    mm_tick(&world, &b, idle_in);
    assert(b.crouching && b.crouch_latch && b.state == MM_STATE_CROUCH);

    mm_body_init(&b, 80, 112, real); mm_tick(&world, &b, idle_in);
    mm_tick(&world, &b, down_press); mm_tick(&world, &b, idle_in);
    for (t = 0; t < 20; ++t) mm_tick(&world, &b, idle_in);
    assert(b.crouching);
    mm_tick(&world, &b, right);
    assert(!b.crouching && !b.crouch_latch && b.state == MM_STATE_WALK);

    mm_body_init(&b, 80, 112, real); mm_tick(&world, &b, idle_in);
    mm_tick(&world, &b, down_press); mm_tick(&world, &b, idle_in);
    mm_tick(&world, &b, jump);
    assert(b.jumped && !b.crouch_latch);
    for (t = 0; t < 100; ++t) mm_tick(&world, &b, idle_in);
    assert(b.grounded && !b.crouching && b.state == MM_STATE_STAND);

    mm_body_init(&b, 80, 112, real); mm_tick(&world, &b, idle_in);
    mm_tick(&world, &b, aim_down); mm_tick(&world, &b, aim_down);
    mm_tick(&world, &b, idle_in);
    assert(!b.crouching && !b.crouch_latch);
    puts("PASS crouch: taps and long holds persist; up, direction or jump ends the crouch");
}
/* Two presses of down less than MM_DOUBLE_TAP_TICKS apart morph, on the ground or in the air, and so does
   a press while crouched. One press does nothing, a late second press after standing up starts a new
   count, and a shot aiming down is no press. */
static void double_tap(void) {
    MmBody b;
    MmRect real = {8, 8, 32, 48};
    MmInput down_press = {.aim_y = 1, .down_pressed = 1}, up_press = {.aim_y = -1, .up_pressed = 1};
    MmInput aim_down = {.aim_y = 1, .down_pressed = 1, .shoot_held = 1}, idle_in = {0};
    int t;
    reset(); floor_at(20);
    mm_body_init(&b, 80, 112, real); mm_tick(&world, &b, idle_in);
    mm_tick(&world, &b, down_press);
    for (t = 0; t < 2; ++t) mm_tick(&world, &b, idle_in);
    assert(!b.ball && b.crouch_latch);
    mm_tick(&world, &b, down_press);
    assert(b.ball && !b.crouch_latch && b.state == MM_STATE_BALL);
    mm_tick(&world, &b, up_press);
    assert(!b.ball);
    assert(b.crouching);
    for (t = 0; t < 10; ++t) mm_tick(&world, &b, idle_in);
    mm_tick(&world, &b, up_press);
    for (t = 0; t < 30; ++t) { mm_tick(&world, &b, idle_in); assert(!b.ball && !b.crouching); }

    mm_body_init(&b, 80, 112, real); mm_tick(&world, &b, idle_in);
    /* A long hold also stays crouched; a new up press first stands up. */
    mm_tick(&world, &b, down_press);
    for (t = 1; t < MM_DOUBLE_TAP_TICKS; ++t) mm_tick(&world, &b, (MmInput){.aim_y = 1});
    mm_tick(&world, &b, idle_in);
    assert(b.crouching);
    mm_tick(&world, &b, up_press);
    assert(!b.crouching);
    mm_tick(&world, &b, down_press);
    assert(!b.ball);
    mm_tick(&world, &b, idle_in); mm_tick(&world, &b, down_press);
    assert(b.ball);

    mm_body_init(&b, 80, 112, real); mm_tick(&world, &b, idle_in);
    mm_tick(&world, &b, aim_down); mm_tick(&world, &b, idle_in); mm_tick(&world, &b, aim_down);
    assert(!b.ball);

    mm_body_init(&b, 80, 60, real); mm_tick(&world, &b, idle_in);
    mm_tick(&world, &b, down_press);
    assert(!b.ball && !b.crouching);
    mm_tick(&world, &b, idle_in); mm_tick(&world, &b, down_press);
    assert(b.ball && !b.grounded && b.state == MM_STATE_BALL);
    for (t = 0; t < 200; ++t) mm_tick(&world, &b, idle_in);
    assert(b.ball && b.grounded);

    /* A kept crouch morphs on the next press of down, long after the window closed. */
    mm_body_init(&b, 80, 112, real); mm_tick(&world, &b, idle_in);
    mm_tick(&world, &b, down_press); mm_tick(&world, &b, idle_in);
    for (t = 0; t < 120; ++t) mm_tick(&world, &b, idle_in);
    assert(b.crouching && !b.ball);
    mm_tick(&world, &b, down_press);
    assert(b.ball && b.state == MM_STATE_BALL);
    puts("PASS double tap: two presses of down morph on the ground or in the air; one press, a shot or a late second press do not");
}
/* Morph rules. Down morphs in the air, but not while aiming down with the shot. A morphed body
   does not wall jump; it can stand up again in the air where the standing box fits. */
static void morph_rules(void) {
    MmBody b;
    MmRect real = {8, 8, 32, 48};
    MmInput idle_in = {0}, aim_down = {.aim_y = 1, .down_pressed = 1, .shoot_held = 1, .shoot_pressed = 1};
    MmInput down_press = {.aim_y = 1, .down_pressed = 1};
    MmInput kick = {.axis = -1, .jump_pressed = 1, .jump_held = 1}, right = {.axis = 1};
    int y, t;
    reset(); floor_at(20);
    mm_body_init(&b, 80, 100, real); mm_tick(&world, &b, idle_in);
    mm_tick(&world, &b, aim_down);
    assert(!b.ball);
    mm_tick(&world, &b, down_press);
    assert(!b.ball);
    mm_tick(&world, &b, idle_in); mm_tick(&world, &b, down_press);
    assert(b.ball);
    /* A wall at x 96. Standing, the body fits flush at x 64 (its box is 4 px wider than the ball's
       at each side); a ball rolls up to x 68 and touches the wall there. */
    reset(); floor_at(20);
    for (y = 0; y < 20; ++y) tiles[y * 64 + 12] = 0;
    mm_body_init(&b, 64, 20, real); mm_tick(&world, &b, idle_in);
    mm_tick(&world, &b, down_press); mm_tick(&world, &b, idle_in); mm_tick(&world, &b, down_press);
    for (t = 0; t < 8; ++t) mm_tick(&world, &b, right);
    assert(b.ball && mm_pixel(b.x) == 68);
    b.spin_jumping = 1;
    mm_tick(&world, &b, kick);
    assert(b.ball && !b.jumped);
    mm_body_init(&b, 64, 20, real); mm_tick(&world, &b, idle_in);
    b.spin_jumping = 1;
    mm_tick(&world, &b, kick);
    assert(!b.ball && b.jumped && b.spin_jumping && b.pose == MM_POSE_WALL_KICK);
    puts("PASS morph: shot aims down in the air without morphing; a ball does not wall jump");
}
/* A 45 degree slope (tile 2 steps rising to the right): a ball that lands on it stands up again. */
static void ball_stands_on_slope(void) {
    MmBody b;
    MmRect real = {8, 8, 32, 48};
    MmInput morph = {.down_pressed = 1, .aim_y = 1}, up = {.up_pressed = 1, .aim_y = -1}, idle_in = {0};
    int x, y, t;
    reset();
    for (x = 0; x < 64; ++x) {
        int row = x < 12 ? 24 : x < 20 ? 35 - x : 16;
        for (y = row + 1; y < 32; ++y) tiles[y * 64 + x] = 0;
        tiles[row * 64 + x] = x >= 12 && x < 20 ? 2 : 0;
    }
    /* Starts in the air above the slope (its feet at y 88, the surface at y 136), then drops onto it. */
    mm_body_init(&b, 120, 40, real); mm_tick(&world, &b, idle_in);
    mm_tick(&world, &b, morph); mm_tick(&world, &b, idle_in); mm_tick(&world, &b, morph);
    for (t = 0; t < 300 && !b.grounded; ++t) mm_tick(&world, &b, idle_in);
    assert(b.grounded && b.ball);
    mm_tick(&world, &b, up);
    assert(!b.ball);
    for (t = 0; t < 30; ++t) { mm_tick(&world, &b, idle_in); assert(b.grounded); }
    puts("PASS ball on a 45 degree slope stands up and stays on the surface");
}
/* Sloped ceilings: the shape pixel by pixel, a jump straight up stops against it, and a jump toward it slides
   down along it with its speed, as the original does. */
static void ceilings(void) {
    int side, x, y, t, x0, y0, w, h;
    for (side = 0; side < 2; ++side) {
        reset(); tiles[10 * 64 + 10] = (unsigned char)(4 + side);
        for (y0 = 76; y0 < 90; ++y0) for (x0 = 76; x0 < 90; ++x0) for (h = 1; h < 12; h += 2) for (w = 1; w < 12; w += 2) {
            int expected = 0;
            for (y = y0; y < y0 + h; ++y) for (x = x0; x < x0 + w; ++x)
                if (x >= 80 && x < 88 && y >= 80 && y < 88 && y - 80 <= (side ? 87 - x : x - 80)) expected = 1;
            assert(mm_rect_blocked(&world, (MmRect){x0, y0, x0 + w, y0 + h}) == expected);
        }
    }
    for (side = 0; side < 2; ++side) {
        MmBody b;
        int slid = 0, start, direction = side ? -1 : 1, stopped = 0;
        reset(); floor_at(30);
        for (y = 0; y < 26; ++y) for (x = 0; x < 64; ++x) { /* Comes down from row 14 to row 23 over ten columns. */
            int column = (side ? 63 - x : x) - 26, edge = column < 0 ? 14 : column > 9 ? 24 : 14 + column;
            if (y < edge) tiles[y * 64 + x] = 0;
            else if (y == edge && column >= 0 && column <= 9) tiles[y * 64 + x] = (unsigned char)(4 + side);
        }
        start = side ? 512 - 40 - 200 : 200;
        mm_samus_init(&b, start, 192);
        for (t = 0; t < 4; ++t) mm_tick(&world, &b, idle);
        assert(b.grounded);
        for (t = 0; t < 120; ++t) {
            int before = b.y, vx;
            mm_tick(&world, &b, (MmInput){.axis = t ? direction : 0, .jump_pressed = t == 0, .jump_held = t < 40});
            assert(!mm_blocked(&world, &b, mm_pixel(b.x), mm_pixel(b.y)));
            vx = b.vx * direction;
            if (!b.grounded && b.y > before && mm_blocked(&world, &b, mm_pixel(b.x), mm_pixel(b.y) - 1) && vx > 0) ++slid;
        }
        assert(slid >= 8);
        mm_samus_init(&b, side ? 512 - 40 - 216 : 216, 192);
        for (t = 0; t < 4; ++t) mm_tick(&world, &b, idle);
        for (t = 0; t < 60; ++t) {
            int rising = b.vy < 0;
            mm_tick(&world, &b, (MmInput){.jump_pressed = t == 0, .jump_held = 1});
            if (rising && b.vy >= 0) { assert(mm_blocked(&world, &b, mm_pixel(b.x), mm_pixel(b.y) - 1)); stopped = 1; }
        }
        assert(stopped && b.grounded);
    }
    puts("PASS sloped ceilings: shape by pixel, stop a rise and slide a jump down along them, both sides");
}
/* Under every sloped ceiling of the four rooms Samus jumps left, right and spinning, and is never inside the
   rock; the tile above a diagonal is rock, so nothing gets through. */
static void ceilings_real(void) {
    MmWorld rooms[4] = {{&real_map_1[0][0], rows_288, 288, 156}, {&real_map_2[0][0], rows_64, 64, 32}, {&real_map_3[0][0], rows_160, 160, 32}, {&real_map_4[0][0], rows_160, 160, 162}};
    int room, c, r, t, mode, total = 0, jumps = 0, slides = 0;
    for (room = 0; room < 4; ++room) for (r = 1; r < rooms[room].rows - 1; ++r) for (c = 1; c < rooms[room].columns - 1; ++c) {
        const MmWorld *w = &rooms[room];
        int tile = mm_tile(w, c, r);
        if (tile != 4 && tile != 5) continue;
        ++total;
        assert(mm_tile(w, c, r - 1) != 1);
        for (mode = 0; mode < 4; ++mode) {
            MmBody b;
            int axis = mode & 1 ? 1 : -1, x = c * 8 - 16 - axis * 12, y = r * 8 + 6;
            mm_samus_init(&b, x, y);
            if (mm_blocked(w, &b, x, y)) continue;
            b.vy = -MM_JUMP; b.spin_jumping = mode >> 1; b.pose = mode >> 1 ? MM_POSE_SPIN : MM_POSE_JUMP_UP;
            ++jumps;
            for (t = 0; t < 40; ++t) {
                int before = mm_pixel(b.y), rising = b.vy < 0;
                mm_tick(w, &b, (MmInput){.axis = axis, .jump_held = 1});
                assert(!mm_blocked(w, &b, mm_pixel(b.x), mm_pixel(b.y)));
                if (rising && mm_pixel(b.y) > before) ++slides;
            }
        }
    }
    assert(total > 500 && jumps > 400 && slides > 20);
    printf("PASS sloped ceilings of the four rooms: %d tiles, %d jumps, none inside the rock\n", total, jumps);
}
/* Morphs in the air over every reachable landing of Crateria 1 and presses up. The standing box
   can be blocked by a wall a few pixels away or by a ceiling, so a few spots keep the ball. */
static void ball_stand_real(void) {
    MmWorld crateria = {&real_map_1[0][0], rows_288, 288, 156, 0, 0};
    MmRect real = {8, 8, 32, 48};
    MmInput morph = {.down_pressed = 1, .aim_y = 1}, up = {.up_pressed = 1, .aim_y = -1}, idle_in = {0};
    int x, y, t, slopes = 0, stuck = 0;
    for (x = 16; x < 288 * MM_TILE - 64; x += 6) for (y = 0; y < 156 * MM_TILE - 48; y += 80) {
        MmBody b;
        int c, row, on_slope = 0;
        mm_body_init(&b, x, y, real);
        if (mm_blocked(&crateria, &b, x, y)) continue;
        mm_tick(&crateria, &b, morph); mm_tick(&crateria, &b, idle_in); mm_tick(&crateria, &b, morph);
        if (!b.ball) continue;
        for (t = 0; t < 600 && !b.grounded; ++t) mm_tick(&crateria, &b, idle_in);
        if (!b.grounded) continue;
        row = (mm_pixel(b.y) + real.bottom) / MM_TILE;
        for (c = (mm_pixel(b.x) + real.left) / MM_TILE; c <= (mm_pixel(b.x) + real.right - 1) / MM_TILE; ++c)
            if (mm_tile(&crateria, c, row) == 2 || mm_tile(&crateria, c, row) == 3) on_slope = 1;
        if (!on_slope) continue;
        ++slopes;
        mm_tick(&crateria, &b, up);
        stuck += b.ball;
    }
    assert(slopes >= 100 && stuck * 10 <= slopes);
    printf("PASS ball stands up on Crateria 1 slopes: %d of %d landings still ball (narrow spots)\n", stuck, slopes);
}
/* Ball poses: curling up, rolling, and uncurling to crouch without a jump impulse. */
static void ball_poses(void) {
    MmBody b;
    int t;
    char log[256];
    MmRect real = {8, 8, 32, 48};
    MmInput down_press = {.aim_y = 1, .down_pressed = 1}, up_press = {.aim_y = -1, .up_pressed = 1};
    MmInput idle_in = {0}, jump = {.jump_pressed = 1, .jump_held = 1};
    reset(); floor_at(20);
    mm_body_init(&b, 80, 112, real);
    strcpy(log, "GROUND");
    run_poses(&b, log, idle_in, 1);
    run_poses(&b, log, down_press, 1);
    run_poses(&b, log, idle_in, 10);
    run_poses(&b, log, down_press, 1);
    assert(b.pose == MM_POSE_MORPH && hold_ticks(&b, idle_in, MM_POSE_MORPH) == MM_MORPH_TICKS);
    run_poses(&b, log, jump, 1);
    run_poses(&b, log, idle_in, 100);
    assert(!b.ball && b.grounded && b.pose == MM_POSE_CROUCH);
    /* Jump while in a grounded ball unmorphs, without leaving the floor. */
    mm_tick(&world, &b, down_press);
    for (t = 0; t < MM_MORPH_TICKS; ++t) mm_tick(&world, &b, idle_in);
    run_poses(&b, log, up_press, 1);
    assert(b.pose == MM_POSE_UNMORPH && hold_ticks(&b, idle_in, MM_POSE_UNMORPH) == MM_UNMORPH_TICKS);
    mm_body_init(&b, 80, 112, real);
    strcpy(log, "GROUND");
    run_poses(&b, log, idle_in, 1);
    run_poses(&b, log, down_press, 1);
    run_poses(&b, log, idle_in, 10);
    run_poses(&b, log, down_press, 1);
    run_poses(&b, log, idle_in, 20);
    run_poses(&b, log, jump, 1);
    run_poses(&b, log, idle_in, 100);
    run_poses(&b, log, up_press, 1);
    run_poses(&b, log, idle_in, 20);
    assert(strcmp(log, "GROUND CROUCH_DOWN CROUCH MORPH BALL UNMORPH CROUCH STAND_UP GROUND") == 0);
    puts("PASS ball poses: morph and unmorph take six ticks; jump unmorphs to crouch without lifting");
}
/* Both measured moonwalk directions, then controlled collision and exit cases. */
static void moonwalk(void) {
    MmBody b;
    int side, frame;
    for (side = 0; side < 2; ++side) {
        int direction = side ? 1 : -1;
        reset(); floor_at(20);
        mm_samus_init(&b, 200, 112); mm_tick(&world, &b, idle);
        b.facing_left = side;
        for (frame = 0; frame < (int)(sizeof reference_moonwalk / sizeof *reference_moonwalk); ++frame) {
            mm_tick(&world, &b, (MmInput){.axis = direction, .shoot_held = 1, .run_held = 1});
            assert(b.x == 200 * MM_UNIT + direction * reference_moonwalk[frame][0]);
            assert(b.facing_left == side && b.grounded && b.moonwalk_ticks);
            assert((b.moonwalk_ticks - 1) / MM_MOONWALK_FRAME_TICKS == reference_moonwalk[frame][1]);
            assert(!b.run_extra && !b.turn_pose_ticks);
        }
        /* Stopping consumes the previous speed once, then stands still without turning. */
        { int x = b.x;
          mm_tick(&world, &b, (MmInput){.shoot_held = 1});
          assert(!b.moonwalk_ticks && b.x == x + direction * MM_MOONWALK_SPEED);
          x = b.x; mm_tick(&world, &b, (MmInput){.shoot_held = 1});
          assert(b.x == x && b.facing_left == side);
        }
        mm_tick(&world, &b, (MmInput){.axis = direction, .shoot_held = 1});
        mm_tick(&world, &b, (MmInput){.axis = direction, .shoot_held = 1});
        mm_tick(&world, &b, (MmInput){.axis = direction});
        assert(!b.moonwalk_ticks && b.turn_pose_ticks);
        for (frame = 0; frame < 10; ++frame) mm_tick(&world, &b, (MmInput){.axis = direction});
        assert(b.facing_left != side);
        /* Disabled option preserves ordinary turning. */
        mm_samus_init(&b, 200, 112); mm_tick(&world, &b, idle);
        b.facing_left = side; b.moonwalk_enabled = 0;
        mm_tick(&world, &b, (MmInput){.axis = direction, .shoot_held = 1});
        assert(!b.moonwalk_ticks && b.turn_pose_ticks);
        /* A wall in the backward path still stops the swept movement. */
        mm_samus_init(&b, side ? 199 : 197, 112); mm_tick(&world, &b, idle);
        b.facing_left = side;
        tiles[19 * world.columns + (side ? 28 : 25)] = 0;
        for (frame = 0; frame < 100; ++frame) {
            mm_tick(&world, &b, (MmInput){.axis = direction, .shoot_held = 1});
            assert(!mm_blocked(&world, &b, mm_pixel(b.x), mm_pixel(b.y)));
        }
        assert(mm_pixel(b.x) == (side ? 199 : 193));
        /* Walking backward off a ledge immediately leaves the grounded animation. */
        reset(); floor_at(20);
        for (frame = 0; frame < world.columns; ++frame)
            if (side ? frame >= 28 : frame < 26) tiles[20 * world.columns + frame] = 1;
        mm_samus_init(&b, 200, 112); mm_tick(&world, &b, idle); b.facing_left = side;
        { int fell = 0;
          for (frame = 0; frame < 110; ++frame) {
              mm_tick(&world, &b, (MmInput){.axis = direction, .shoot_held = 1});
              if (!b.grounded) { fell = 1; assert(!b.moonwalk_ticks); }
          }
          assert(fell);
        }
    }
    /* Diagonal moonwalk (3.3.6): poses 75-78 reuse the measured frontal speed and
       cycle. Both aim inputs (up/down with direction, Y/Z) keep moonwalking, and
       releasing the aim returns to the frontal strip without stopping. */
    for (side = 0; side < 2; ++side) {
        int direction = side ? 1 : -1, diagonal;
        for (diagonal = 0; diagonal < 2; ++diagonal) {
            reset(); floor_at(20);
            mm_samus_init(&b, 200, 112); mm_tick(&world, &b, idle);
            b.facing_left = side;
            for (frame = 0; frame < 20; ++frame) {
                MmInput in = {.axis = direction, .shoot_held = 1};
                if (diagonal) in.aim_diagonal = diagonal < 2 ? (frame % 2 ? -1 : 1) : 0;
                else in.aim_y = frame % 2 ? -1 : 1;
                mm_tick(&world, &b, in);
                assert(b.moonwalk_ticks && b.grounded && !b.crouching);
                assert(b.aim == (diagonal ? (in.aim_diagonal < 0 ? MM_AIM_DIAG_UP : MM_AIM_DIAG_DOWN) :
                    (in.aim_y < 0 ? MM_AIM_DIAG_UP : MM_AIM_DIAG_DOWN)));
                assert((b.moonwalk_ticks - 1) / MM_MOONWALK_FRAME_TICKS == frame / MM_MOONWALK_FRAME_TICKS);
                assert(b.x == 200 * MM_UNIT + direction * frame * MM_MOONWALK_SPEED);
            }
            mm_tick(&world, &b, (MmInput){.axis = direction, .shoot_held = 1});
            assert(b.moonwalk_ticks && b.aim == MM_AIM_FORWARD);
        }
    }
    /* Jump from a frontal moonwalk (3.3.7): normal jump (no spin) with the BF/C0
       turn pose for six ticks on the old facing. Diagonal moonwalk jumps keep
       the spin (C1-C4 rows are not on the sheet yet). */
    for (side = 0; side < 2; ++side) {
        int direction = side ? 1 : -1, diagonal;
        for (diagonal = 0; diagonal < 2; ++diagonal) {
            reset(); floor_at(20);
            mm_samus_init(&b, 200, 112); mm_tick(&world, &b, idle);
            b.facing_left = side;
            for (frame = 0; frame < 5; ++frame)
                mm_tick(&world, &b, (MmInput){.axis = direction, .shoot_held = 1,
                    .aim_diagonal = diagonal ? -1 : 0});
            assert(b.moonwalk_ticks);
            mm_tick(&world, &b, (MmInput){.axis = direction, .shoot_held = 1, .jump_held = 1,
                .jump_pressed = 1, .aim_diagonal = diagonal ? -1 : 0});
            assert(b.jumped && !b.moonwalk_ticks);
            if (diagonal) assert(b.spin_jumping && !b.moonwalk_jump);
            else {
                assert(!b.spin_jumping && b.moonwalk_jump);
                assert(b.turn_pose_ticks == MM_TURN_POSE_TICKS && b.turn_pose_left == side);
                /* The flag lasts through the air turnaround (steer re-arms the
                   turn pose), then clears with it. */
                for (frame = 0; frame < 20 && b.moonwalk_jump; ++frame)
                    mm_tick(&world, &b, (MmInput){.axis = direction, .shoot_held = 1, .jump_held = 1});
                assert(!b.moonwalk_jump && frame > MM_TURN_POSE_TICKS);
            }
        }
    }
    puts("PASS moonwalk: 110 archived displacements/frames both facings, stop, fire release, option and walls");
}

/* Original wall_open timing applied to both facings; collision is a controlled fixture. */
static void wall_jump_animation(void) {
    MmBody b;
    int side, y, frame;
    for (side = 0; side < 2; ++side) {
        int wall = side ? 48 : 16;
        reset(); floor_at(30);
        for (y = 0; y < 30; ++y) tiles[y * 64 + wall] = 0;
        mm_samus_init(&b, side ? 359 : 121, 144);
        b.spin_jumping = 1; b.pose = MM_POSE_SPIN;
        for (frame = 0; frame < (int)(sizeof reference_wall_frames / sizeof *reference_wall_frames); ++frame) {
            mm_tick(&world, &b, (MmInput){.axis = side ? -1 : 1,
                    .jump_pressed = frame == 0, .jump_held = 1});
            assert(!b.grounded && b.pose == MM_POSE_WALL_KICK);
            assert(b.jump_frame == reference_wall_frames[frame]);
            assert(b.hitbox.bottom - b.hitbox.top == (frame ? 38 : 24));
            assert(b.vx == (side ? -1 : 1) * reference_wall_speeds[frame]);
            if (!frame) assert(b.x == (side ? 359 : 121) * MM_UNIT && b.y == 144 * MM_UNIT);
        }
        mm_tick(&world, &b, (MmInput){.shoot_pressed = 1, .jump_held = 1});
        assert(!b.spin_jumping && b.pose != MM_POSE_WALL_KICK);
        assert(b.jump_frame <= 5);
        for (frame = 0; frame < 200; ++frame) mm_tick(&world, &b, idle);
        assert(b.grounded && b.pose == MM_POSE_GROUND);
    }
    puts("PASS wall kick: 80 archived animation frames, both facings, transient box, delayed takeoff, shooting exits");
}

/* A wall jump needs all three: a spin jump, a wall touched (up to MM_WALL_REACH px behind) and the
   d-pad pressed away from it. Pressing into the wall, no direction or a jump without spin do nothing. */
static void wall_jump_rules(void) {
    MmBody b;
    MmRect real = {8, 8, 32, 48};
    MmInput away = {.axis = -1, .jump_pressed = 1, .jump_held = 1};
    MmInput into = {.axis = 1, .jump_pressed = 1, .jump_held = 1};
    MmInput none = {.jump_pressed = 1, .jump_held = 1};
    int y, gap;
    reset(); floor_at(20);
    for (y = 0; y < 20; ++y) tiles[y * 64 + 12] = 0;
    /* In the air with the standing box flush against the wall at x 96 (body x 64). */
#define AIRBORNE(x, spin) (mm_body_init(&b, (x), 40, real), b.spin_jumping = (spin), b.vy = -MM_UNIT)
    AIRBORNE(64, 1); mm_tick(&world, &b, away);
    /* The kick faces away from the wall and accelerates from rest, as a spin does. */
    assert(b.jumped && b.facing_left && b.vx == 0 && b.pose == MM_POSE_WALL_KICK);
    mm_tick(&world, &b, (MmInput){.axis = -1, .jump_held = 1});
    assert(b.vx == -MM_AIR_ACCEL);
    mm_tick(&world, &b, (MmInput){.jump_held = 1});
    assert(b.vx == -REFERENCE_WALL_SPEED); /* Releasing the d-pad preserves spin momentum. */
    AIRBORNE(64, 0); mm_tick(&world, &b, away);
    assert(!b.jumped && b.pose != MM_POSE_WALL_KICK);
    AIRBORNE(64, 1); mm_tick(&world, &b, into);
    assert(!b.jumped && b.pose != MM_POSE_WALL_KICK);
    AIRBORNE(64, 1); mm_tick(&world, &b, none);
    assert(!b.jumped && b.pose != MM_POSE_WALL_KICK);
    for (gap = 1; gap < MM_WALL_REACH; ++gap) {
        AIRBORNE(64 - gap, 1); mm_tick(&world, &b, away);
        assert(b.jumped && b.pose == MM_POSE_WALL_KICK);
    }
    AIRBORNE(64 - MM_WALL_REACH, 1); mm_tick(&world, &b, away);
    assert(!b.jumped && b.pose != MM_POSE_WALL_KICK);
#undef AIRBORNE
    puts("PASS wall jump rules: only in a spin, touching a wall and pressing away from it");
}
/* The aim follows the d-pad while it is held, shot or not. Down crouches on the ground and aims
   down only in the air or, with a direction, down and forward while walking. */
static void aiming(void) {
    MmBody b;
    MmRect real = {8, 8, 32, 48};
    MmInput up = {.aim_y = -1}, up_right = {.aim_y = -1, .axis = 1}, down = {.aim_y = 1};
    MmInput down_right = {.aim_y = 1, .axis = 1}, shoot = {.shoot_held = 1, .shoot_pressed = 1};
    int t;
    reset(); floor_at(20);
    mm_body_init(&b, 80, 112, real); mm_tick(&world, &b, idle);
    assert(b.aim == MM_AIM_FORWARD && !b.shoot_pose_timer);
    mm_tick(&world, &b, up);
    assert(b.aim == MM_AIM_UP && !b.shoot_pose_timer);
    mm_tick(&world, &b, up_right);
    assert(b.aim == MM_AIM_DIAG_UP && b.vx > 0);
    mm_tick(&world, &b, down_right);
    assert(b.aim == MM_AIM_DIAG_DOWN && b.vx > 0 && !b.crouching);
    mm_tick(&world, &b, down);
    assert(b.aim == MM_AIM_FORWARD && b.crouching);
    mm_body_init(&b, 80, 112, real); mm_tick(&world, &b, idle);
    mm_tick(&world, &b, shoot);
    for (t = 0; t < 30; ++t) mm_tick(&world, &b, (MmInput){.shoot_held = 1});
    assert(b.shoot_pose_timer == MM_SHOOT_POSE_TICKS);
    for (t = 0; t < MM_SHOOT_POSE_TICKS; ++t) mm_tick(&world, &b, idle);
    assert(!b.shoot_pose_timer);
    mm_body_init(&b, 80, 40, real); mm_tick(&world, &b, idle);
    mm_tick(&world, &b, down);
    assert(!b.grounded && b.aim == MM_AIM_DOWN);
    /* Pressing the other way in the air turns around first, as in Super Metroid. */
    for (t = 0; t < MM_TURN_TICKS; ++t) mm_tick(&world, &b, (MmInput){.aim_y = 1, .axis = -1});
    assert(!b.grounded && b.aim == MM_AIM_DIAG_DOWN && b.facing_left);
    puts("PASS aim: up, up-forward, down-forward walking, down in the air; the shooting pose holds while firing");
}
/* The beam leaves from the given muzzle along the aim, and not when the cannon is inside a wall. */
static void beam_from_muzzle(void) {
    MmBody b;
    MmWeapon w;
    MmRect real = {8, 8, 32, 48};
    MmCamera camera = {0, 0};
    MmInput shoot = {.shoot_held = 1, .shoot_pressed = 1};
    int y;
    reset(); floor_at(20);
    mm_body_init(&b, 80, 112, real); mm_tick(&world, &b, idle);
    mm_weapon_init(&w);
    mm_weapon_tick(&w, &world, &b, shoot, camera, 33, 21);
    assert(w.fired && w.beams[0].active && w.beams[0].vy == 0 && w.beams[0].vx == 1040);
    assert(w.beams[0].x == (80 + 33) * MM_UNIT + 1040 && w.beams[0].y == (112 + 21) * MM_UNIT);
    b.aim = MM_AIM_DIAG_UP; b.facing_left = 1;
    mm_weapon_init(&w);
    mm_weapon_tick(&w, &world, &b, shoot, camera, 2, 1);
    assert(w.beams[0].active && w.beams[0].vx == -699 && w.beams[0].vy == -699);
    b.aim = MM_AIM_DOWN;
    mm_weapon_init(&w);
    mm_weapon_tick(&w, &world, &b, shoot, camera, 10, 35);
    assert(w.beams[0].active && w.beams[0].vx == 0 && w.beams[0].vy == 1040);
    /* A wall at x 112-119, between the body centre (x 100) and a forward muzzle (x 113). */
    for (y = 0; y < 20; ++y) tiles[y * 64 + 14] = 0;
    b.aim = MM_AIM_FORWARD; b.facing_left = 0;
    mm_weapon_init(&w);
    mm_weapon_tick(&w, &world, &b, shoot, camera, 33, 21);
    assert(!w.beams[0].active);
    puts("PASS beam leaves from the muzzle along the aim, never from inside a wall");
}
/* The cannon trace tests the same points as the original formula (body centre + offset * step / steps,
   rounded toward zero) and stops at the same wall, now without a division per step. Checked for every
   muzzle offset up to 24 px against a full tile, both slopes and a door cap, over a block of positions. */
static int reference_trace(const MmWorld *w, int bx, int by, int ex, int ey, int *hit_x, int *hit_y) {
    int steps = abs(ex) > abs(ey) ? abs(ex) : abs(ey), step;
    for (step = 1; step <= steps; ++step) {
        int x = bx + ex * step / steps, y = by + ey * step / steps;
        MmRect r = {x - MM_BEAM_RADIUS, y - MM_BEAM_RADIUS, x + MM_BEAM_RADIUS, y + MM_BEAM_RADIUS};
        if (mm_rect_blocked(w, r)) { *hit_x = x; *hit_y = y; return 1; }
    }
    return 0;
}
static void cannon_trace_matches_formula(void) {
    static const int kinds[6] = {0, 2, 3, 4, 5, -1}; /* solid tile, the slopes, then a door cap */
    MmBody b;
    MmCamera camera = {0, 0};
    MmInput shoot = {.shoot_held = 1, .shoot_pressed = 1};
    MmRect cap = {0, 0, 8, 24};
    int checked = 0, hits = 0, kind, tx, ty, ex, ey;
    mm_samus_init(&b, 240, 100);
    for (kind = 0; kind < 6; ++kind)
        for (ty = 10; ty < 20; ++ty)
            for (tx = 28; tx < 38; ++tx) {
                /* Nothing solid is ever inside the body: the trace does not look there. */
                if (tx * 8 < 272 && tx * 8 + 8 > 248 && ty * 8 < 136 && ty * 8 + (kinds[kind] < 0 ? 24 : 8) > 108) continue;
                reset();
                world.solids = 0; world.solid_count = 0;
                if (kinds[kind] >= 0) tiles[ty * 64 + tx] = (unsigned char)kinds[kind];
                else { cap.left = tx * 8; cap.top = ty * 8; cap.right = cap.left + 8; cap.bottom = cap.top + 24;
                       world.solids = &cap; world.solid_count = 1; }
                for (ey = -24; ey <= 24; ++ey)
                    for (ex = -24; ex <= 24; ++ex) {
                        MmWeapon w;
                        int hit_x = 0, hit_y = 0, expected = reference_trace(&world, 260, 124, ex, ey, &hit_x, &hit_y);
                        mm_weapon_init(&w);
                        w.selected = MM_WEAPON_MISSILE; /* A missile does not move on its spawn tick. */
                        mm_weapon_tick(&w, &world, &b, shoot, camera, 20 + ex, 24 + ey);
                        assert(w.fired && (w.beams[0].impact_ticks != 0) == expected);
                        if (expected) { assert(w.beams[0].impact_x == hit_x && w.beams[0].impact_y == hit_y); ++hits; }
                        ++checked;
                    }
            }
    world.solids = 0; world.solid_count = 0;
    assert(hits > 10000 && checked > hits);
    puts("PASS cannon trace: same impact points as the divide-per-step formula, walls, slopes and door caps");
}
/* A shot in flight moves with one test on the box around its whole path; it must stop on the same
   pixel as the walk that tests every crossed pixel. */
static void beam_flight_matches_pixel_walk(void) {
    static const int kinds[6] = {0, 2, 3, 4, 5, -1};
    static const int speeds[][2] = {{1040, 0}, {-1040, 0}, {0, 1040}, {0, -1040}, {699, 699}, {-699, 699},
                                    {699, -699}, {-699, -699}, {1520, 0}, {-1520, -16}, {0, 1536}};
    MmBody b;
    MmCamera camera = {0, 0};
    MmRect cap = {0, 0, 8, 24};
    int checked = 0, hits = 0, kind, tx, ty, v, bx, by;
    mm_samus_init(&b, 0, 0);
    for (kind = 0; kind < 6; ++kind)
        for (ty = 12; ty < 16; ++ty)
            for (tx = 30; tx < 36; ++tx) {
                reset();
                world.solids = 0; world.solid_count = 0;
                if (kinds[kind] >= 0) tiles[ty * 64 + tx] = (unsigned char)kinds[kind];
                else { cap.left = tx * 8; cap.top = ty * 8; cap.right = cap.left + 8; cap.bottom = cap.top + 24;
                       world.solids = &cap; world.solid_count = 1; }
                for (v = 0; v < 11; ++v)
                    for (by = 90; by < 150; by += 3)
                        for (bx = 232; bx < 272; bx += 3) {
                            MmWeapon w;
                            MmBeam ref;
                            int x, y, nx, ny, hit = 0;
                            mm_weapon_init(&w);
                            w.beams[0] = (MmBeam){1, bx * MM_UNIT + 77, by * MM_UNIT + 31, speeds[v][0], speeds[v][1],
                                                  60, MM_BEAM_DAMAGE, MM_SHOT_BEAM, 0, 0, 0};
                            ref = w.beams[0];
                            if (ref.vx) ref.vx += ref.vx > 0 ? MM_BEAM_ACCEL : -MM_BEAM_ACCEL;
                            if (ref.vy) ref.vy += ref.vy > 0 ? MM_BEAM_ACCEL : -MM_BEAM_ACCEL;
                            x = mm_pixel(ref.x); y = mm_pixel(ref.y);
                            nx = mm_pixel(ref.x + ref.vx); ny = mm_pixel(ref.y + ref.vy);
                            while (x != nx || y != ny) {
                                MmRect r;
                                if (x != nx) x += x < nx ? 1 : -1;
                                if (y != ny) y += y < ny ? 1 : -1;
                                r = (MmRect){x - MM_BEAM_RADIUS, y - MM_BEAM_RADIUS, x + MM_BEAM_RADIUS, y + MM_BEAM_RADIUS};
                                if (mm_rect_blocked(&world, r)) { hit = 1; break; }
                            }
                            mm_weapon_tick(&w, &world, &b, idle, camera, 20, 24);
                            if (hit) {
                                assert(!w.beams[0].active && w.beams[0].impact_ticks == MM_IMPACT_TICKS);
                                assert(w.beams[0].impact_x == x && w.beams[0].impact_y == y);
                                ++hits;
                            } else {
                                assert(w.beams[0].impact_ticks == 0);
                                assert(w.beams[0].x == ref.x + ref.vx && w.beams[0].y == ref.y + ref.vy);
                            }
                            ++checked;
                        }
            }
    world.solids = 0; world.solid_count = 0;
    assert(hits > 2000 && checked > hits);
    puts("PASS beam flight: same stopping pixel as testing every crossed pixel, walls, slopes and door caps");
}
/* Reference: Mesen crouch_morph, down_hold, morph_jump and morph_up_hold. */
static void measured_postures(void) {
    MmBody b;
    MmInput down = {.aim_y = 1, .down_pressed = 1};
    MmInput up = {.aim_y = -1, .up_pressed = 1};
    MmInput jump = {.jump_pressed = 1, .jump_held = 1};
    MmRect real = {8, 8, 32, 48};
    int side, t, x, y;
    for (side = 0; side < 2; ++side) {
        reset(); floor_at(20);
        mm_body_init(&b, 80, 112, real); mm_tick(&world, &b, idle);
        b.facing_left = side;
        mm_tick(&world, &b, down);
        assert(hold_ticks(&b, idle, MM_POSE_CROUCH_DOWN) == 3);
        mm_tick(&world, &b, down);
        assert(hold_ticks(&b, idle, MM_POSE_MORPH) == 6);
        y = b.y;
        mm_tick(&world, &b, jump);
        assert(!b.ball && b.crouching && b.grounded && !b.jumped && b.y == y && b.vy == 0);
        assert(hold_ticks(&b, (MmInput){.jump_held = 1}, MM_POSE_UNMORPH) == 6);
        for (t = 0; t < 30; ++t) mm_tick(&world, &b, (MmInput){.jump_held = 1});
        assert(b.crouching && b.grounded);
        mm_tick(&world, &b, up);
        assert(hold_ticks(&b, idle, MM_POSE_STAND_UP) == 3);
        mm_tick(&world, &b, down); mm_tick(&world, &b, idle); mm_tick(&world, &b, down);
        for (t = 0; t < 10; ++t) mm_tick(&world, &b, idle);
        /* Ceiling allows crouch (24 px) but not standing (40 px). */
        for (t = 0; t <= 16; ++t) for (x = 8; x <= 16; ++x) tiles[t * 64 + x] = 0;
        mm_tick(&world, &b, up);
        assert(!b.ball && b.crouching && !mm_blocked(&world, &b, mm_pixel(b.x), mm_pixel(b.y)));
        for (t = 0; t < 30; ++t) mm_tick(&world, &b, (MmInput){.aim_y = -1});
        assert(b.crouching); /* Held up does not become another press. */
        mm_tick(&world, &b, up);
        assert(b.crouching); /* Standing is still blocked. */
        mm_tick(&world, &b, jump);
        assert(!b.jumped && b.grounded && !mm_blocked(&world, &b, mm_pixel(b.x), mm_pixel(b.y)));
        reset(); floor_at(30);
        mm_body_init(&b, 100, 192, real); mm_tick(&world, &b, idle);
        for (t = 0; t < 12; ++t) mm_tick(&world, &b, (MmInput){.axis = 1});
        mm_tick(&world, &b, (MmInput){.axis = 1, .jump_pressed = 1, .jump_held = 1});
        for (t = 0; t < 150 && !b.grounded; ++t) mm_tick(&world, &b, (MmInput){.jump_held = 1});
        assert(b.pose == MM_POSE_SPIN_LAND && hold_ticks(&b, idle, MM_POSE_SPIN_LAND) == 1);
        /* In the air jump also unmorphs without adding upward speed. */
        reset(); floor_at(30);
        mm_body_init(&b, 80, 40, real);
        mm_tick(&world, &b, down); mm_tick(&world, &b, idle); mm_tick(&world, &b, down);
        for (t = 0; t < 10; ++t) mm_tick(&world, &b, idle);
        y = b.vy;
        mm_tick(&world, &b, jump);
        assert(!b.ball && !b.jumped && !b.grounded && b.vy >= y);
    }
    puts("PASS measured postures: 3/6/6/3 tick transitions, jump unmorphs without lift, crouch fits under low ceilings");
}
static void turn_animation(void) {
    int side, air, t;
    for (side = 0; side < 2; ++side) for (air = 0; air < 2; ++air) {
        MmBody b;
        MmInput opposite = {.axis = side ? 1 : -1, .jump_held = 1};
        reset(); floor_at(30);
        mm_body_init(&b, 100, 192, (MmRect){8, 8, 32, 48});
        mm_tick(&world, &b, idle); b.facing_left = side;
        if (air) {
            mm_tick(&world, &b, (MmInput){.jump_pressed = 1, .jump_held = 1});
            for (t = 0; t < 12; ++t) mm_tick(&world, &b, (MmInput){.jump_held = 1});
        }
        for (t = 0; t < MM_TURN_POSE_TICKS; ++t) {
            mm_tick(&world, &b, opposite);
            assert(b.turn_pose_ticks == MM_TURN_POSE_TICKS - t && b.turn_pose_left == side);
            assert(b.grounded == !air);
        }
        mm_tick(&world, &b, opposite);
        assert(!b.turn_pose_ticks && b.facing_left != side);
        /* Spin and morph cancel a pending normal turn instead of displaying it. */
        b.turn_pose_ticks = 3; b.spin_jumping = 1; b.grounded = 0; b.vy = -MM_JUMP;
        mm_tick(&world, &b, (MmInput){.jump_held = 1});
        assert(!b.turn_pose_ticks);
        b.turn_pose_ticks = 3; b.ball = 1;
        mm_tick(&world, &b, idle);
        assert(!b.turn_pose_ticks);
    }
    puts("PASS turn animation: six ticks, old-facing strips on ground and in air; spin/ball cancel");
}
static void normal_jump_animation(void) {
    int side, short_hop;
    for (side = 0; side < 2; ++side) for (short_hop = 0; short_hop < 2; ++short_hop) {
        MmBody b;
        int t, descent[6] = {0}, seen_ascent_hold = 0, previous = 0;
        reset(); floor_at(30);
        mm_body_init(&b, 100, 192, (MmRect){8, 8, 32, 48});
        mm_tick(&world, &b, idle);
        b.facing_left = side;
        mm_tick(&world, &b, (MmInput){.jump_pressed = 1, .jump_held = 1});
        for (t = 0; t < 150 && !b.grounded; ++t) {
            mm_tick(&world, &b, (MmInput){.jump_held = !short_hop || t < 10});
            if (b.grounded) break;
            if (b.pose == MM_POSE_JUMP_UP && b.jump_frame == 1) seen_ascent_hold = 1;
            if (b.vy > 0) {
                assert(b.pose == MM_POSE_FALL && !b.falling);
                assert(b.jump_frame >= 2 && b.jump_frame <= 5 && b.jump_frame >= previous);
                previous = b.jump_frame;
                ++descent[b.jump_frame];
            }
        }
        assert(b.grounded && seen_ascent_hold);
        assert(descent[2] == 4 && descent[3] == 4 && descent[4] == 4 && descent[5] > 4);
        assert(b.jump_frame == 0);
    }
    puts("PASS normal jump frames: held ascent, four ticks each on descent 2/3/4, held final frame; both facings and short hop");
}
static void measured_beams(void) {
    const MmAim aims[] = {MM_AIM_FORWARD, MM_AIM_UP, MM_AIM_DOWN, MM_AIM_DIAG_UP, MM_AIM_DIAG_DOWN};
    int side, a, t;
    MmBody b;
    MmWeapon w;
    MmCamera camera = {0, 0};
    reset();
    mm_body_init(&b, 108, 88, (MmRect){8, 8, 32, 48});
    for (side = 0; side < 2; ++side) for (a = 0; a < 5; ++a) {
        int dx = a == 1 || a == 2 ? 0 : side ? -1 : 1;
        int dy = a == 1 || a == 3 ? -1 : a == 2 || a == 4 ? 1 : 0;
        int x = 128 * MM_UNIT, y = 112 * MM_UNIT;
        b.aim = aims[a]; b.facing_left = side;
        mm_weapon_init(&w);
        for (t = 0; t < 16; ++t) {
            int speed = a >= 3 ? reference_beam_up_right[t][0] : reference_beam_up[t][1];
            mm_weapon_tick(&w, &world, &b, t ? idle : (MmInput){.shoot_held = 1}, camera, 20, 24);
            x += dx * speed; y += dy * speed;
            assert(w.beams[0].active && w.beams[0].vx == dx * speed && w.beams[0].vy == dy * speed);
            assert(w.beams[0].x == x && w.beams[0].y == y);
        }
    }
    b.aim = MM_AIM_FORWARD; b.facing_left = 0;
    mm_weapon_init(&w);
    for (t = 0; t < 70; ++t) {
        mm_weapon_tick(&w, &world, &b, (MmInput){.shoot_held = 1}, camera, 20, 24);
        assert(w.fired == (t == 0 || t == 15 || t == 40 || t == 65));
    }
    mm_weapon_init(&w);
    for (t = 0; t < 40; ++t) {
        mm_weapon_tick(&w, &world, &b, (MmInput){.shoot_held = !(t & 1), .shoot_pressed = !(t & 1)}, camera, 20, 24);
        assert(w.fired == (t == 0 || t == 16 || t == 32));
    }
    mm_weapon_init(&w);
    for (t = 0; t < MM_BEAM_COUNT; ++t)
        w.beams[t] = (MmBeam){.active = 1, .x = 128 * MM_UNIT, .y = 112 * MM_UNIT, .life = 60};
    mm_weapon_tick(&w, &world, &b, (MmInput){.shoot_held = 1}, camera, 20, 24);
    assert(!w.fired && !w.cooldown);
    puts("PASS beam: 16 exact original velocity samples/trajectory, eight directions, 15/25 cadence, rapid taps and full pool");
}
static void beam_impacts(void) {
    MmBody b;
    MmWeapon w;
    MmCamera camera = {0, 0};
    int y, t;
    reset();
    mm_body_init(&b, 80, 64, (MmRect){8, 8, 32, 48});
    for (y = 0; y < 20; ++y) tiles[y * 64 + 16] = 0;
    mm_weapon_init(&w);
    mm_weapon_tick(&w, &world, &b, (MmInput){.shoot_held = 1}, camera, 33, 21);
    for (t = 0; t < 3; ++t) mm_weapon_tick(&w, &world, &b, idle, camera, 33, 21);
    assert(!w.beams[0].active && w.beams[0].impact_ticks == MM_IMPACT_TICKS);
    assert(w.beams[0].impact_x == 127 && w.beams[0].impact_y == 85);
    for (t = 0; t < MM_IMPACT_TICKS; ++t) mm_weapon_tick(&w, &world, &b, idle, camera, 33, 21);
    assert(!w.beams[0].impact_ticks);
    /* Leaving the screen is not a wall impact. */
    mm_weapon_init(&w);
    w.beams[0] = (MmBeam){.active = 1, .x = 260 * MM_UNIT, .y = 40 * MM_UNIT,
                         .vx = MM_BEAM_SPEED, .life = 60};
    mm_weapon_tick(&w, &world, &b, idle, camera, 33, 21);
    assert(!w.beams[0].active && !w.beams[0].impact_ticks);
    /* Accelerating beams still sweep thin walls even above their normal speed. */
    mm_weapon_init(&w);
    w.beams[0] = (MmBeam){.active = 1, .x = 80 * MM_UNIT, .y = 85 * MM_UNIT,
                         .vx = 80 * MM_UNIT, .life = 60};
    mm_weapon_tick(&w, &world, &b, idle, camera, 33, 21);
    assert(!w.beams[0].active && w.beams[0].impact_ticks == MM_IMPACT_TICKS && w.beams[0].impact_x == 127);
    puts("PASS beam impact at swept wall contact, expires after 10 ticks; no impact off screen");
}
/* Reference: Mesen missile_right, missile_up_right and super_right, in the Landing Site.
   Every trajectory is compared against the archived original velocities, Q8.8. */
static void measured_missiles(void) {
    const int (*traces[3])[2] = {reference_missile_right, reference_missile_up_right, reference_super_right};
    const int weapons[3] = {MM_WEAPON_MISSILE, MM_WEAPON_MISSILE, MM_WEAPON_SUPER};
    MmBody b;
    MmWeapon w;
    MmCamera camera = {0, 0};
    int s, t;
    for (s = 0; s < 3; ++s) {
        reset();
        mm_body_init(&b, 60, 88, (MmRect){8, 8, 32, 48});
        b.aim = s == 1 ? MM_AIM_DIAG_UP : MM_AIM_FORWARD;
        mm_weapon_init(&w);
        w.missiles = w.supers = 1;
        w.selected = weapons[s];
        for (t = 0; t < 16; ++t) {
            mm_weapon_tick(&w, &world, &b, t ? idle : (MmInput){.shoot_held = 1, .shoot_pressed = 1},
                           camera, 20, 24);
            assert(w.beams[0].active && w.beams[0].vx == traces[s][t][0] && w.beams[0].vy == traces[s][t][1]);
        }
        assert(w.beams[0].kind == (s == 2 ? MM_SHOT_SUPER : MM_SHOT_MISSILE));
        assert(w.beams[0].damage == (s == 2 ? MM_SUPER_DAMAGE : MM_MISSILE_DAMAGE));
    }
    puts("PASS missiles: 16 exact original velocity samples each for missile, diagonal missile and super");
}

static void missile_loadout(void) {
    MmRect real = {8, 8, 32, 48};
    MmBody b;
    MmWeapon w;
    MmCamera camera = {0, 0};
    MmInput press = {.shoot_held = 1, .shoot_pressed = 1};
    MmInput hold = {.shoot_held = 1};
    int t, fired;
    reset();
    mm_body_init(&b, 60, 88, real);
    mm_weapon_init(&w);
    assert(w.selected == MM_WEAPON_BEAM && w.missiles == MM_START_MISSILES && w.supers == MM_START_SUPERS);
    /* The selector skips the empty super bin and waits for the shot to leave the screen. */
    mm_weapon_cycle(&w); mm_weapon_tick(&w, &world, &b, idle, camera, 20, 24);
    assert(w.selected == MM_WEAPON_MISSILE);
    mm_weapon_cycle(&w); mm_weapon_tick(&w, &world, &b, idle, camera, 20, 24);
    assert(w.selected == MM_WEAPON_BEAM);
    w.missiles = 2; w.selected = MM_WEAPON_MISSILE;
    mm_weapon_tick(&w, &world, &b, press, camera, 20, 24);
    assert(w.fired && w.fired_kind == MM_SHOT_MISSILE && w.missiles == 1 && w.cooldown == MM_MISSILE_COOLDOWN);
    mm_weapon_cycle(&w);
    for (t = 0; t < MM_MISSILE_COOLDOWN - 1; ++t) {
        mm_weapon_tick(&w, &world, &b, hold, camera, 20, 24);
        assert(!w.fired && w.selected == MM_WEAPON_MISSILE && w.cycle_pending); /* Held A does not repeat. */
    }
    mm_weapon_tick(&w, &world, &b, press, camera, 20, 24);
    assert(w.fired && w.missiles == 0 && w.selected == MM_WEAPON_BEAM);
    /* Nothing left: the trigger is dead until ammo comes back. */
    fired = w.fired;
    for (t = 0; t < 30; ++t) mm_weapon_tick(&w, &world, &b, press, camera, 20, 24);
    assert(w.selected == MM_WEAPON_BEAM && !w.missiles && fired);
    /* A super has its own cooldown, and the pool never takes a fourth shot. */
    mm_weapon_init(&w); w.supers = 4; w.selected = MM_WEAPON_SUPER;
    mm_weapon_tick(&w, &world, &b, press, camera, 20, 24);
    assert(w.fired && w.supers == 3 && w.cooldown == MM_SUPER_COOLDOWN);
    for (t = 0; t < MM_SUPER_COOLDOWN - 1; ++t) {
        mm_weapon_tick(&w, &world, &b, hold, camera, 20, 24);
        assert(!w.fired);
    }
    mm_weapon_tick(&w, &world, &b, press, camera, 20, 24);
    assert(w.fired && w.supers == 2);
    puts("PASS missile loadout: SELECT cycles past empty bins, press-only fire, 10/20 cooldowns, auto-deselect at zero");
}

static void expect_samus_box(const MmBody *b, MmHitboxKind kind) {
    assert(b->hitbox.right - b->hitbox.left == reference_hitboxes[kind][0]);
    assert(b->hitbox.bottom - b->hitbox.top == reference_hitboxes[kind][1]);
}

static void samus_hitboxes(void) {
    MmBody b;
    MmInput down = {.aim_y = 1, .down_pressed = 1}, up = {.aim_y = -1, .up_pressed = 1};
    MmInput jump = {.jump_pressed = 1, .jump_held = 1};
    int kind, side, t, foot, centre;
    assert(sizeof(reference_hitboxes) / sizeof(reference_hitboxes[0]) == MM_BOX_COUNT);
    for (kind = 0; kind < MM_BOX_COUNT; ++kind) {
        MmRect r = mm_samus_boxes[kind];
        assert(r.right - r.left == reference_hitboxes[kind][0] && r.bottom - r.top == reference_hitboxes[kind][1]);
    }
    for (side = 0; side < 2; ++side) {
        reset(); floor_at(30);
        mm_samus_init(&b, 100, 192); mm_tick(&world, &b, idle);
        b.facing_left = side;
        expect_samus_box(&b, MM_BOX_STAND);
        foot = b.y + b.hitbox.bottom * MM_UNIT;
        centre = b.y + (b.hitbox.top + b.hitbox.bottom) * MM_UNIT / 2;
        mm_tick(&world, &b, down);
        expect_samus_box(&b, MM_BOX_CROUCH);
        assert(b.y + b.hitbox.bottom * MM_UNIT == foot);
        assert(b.y + (b.hitbox.top + b.hitbox.bottom) * MM_UNIT / 2 == centre + 5 * MM_UNIT);
        mm_tick(&world, &b, idle); mm_tick(&world, &b, down);
        expect_samus_box(&b, MM_BOX_BALL);
        assert(b.y + b.hitbox.bottom * MM_UNIT == foot);
        for (t = 0; t < 6; ++t) mm_tick(&world, &b, idle);
        mm_tick(&world, &b, up); expect_samus_box(&b, MM_BOX_CROUCH);
        for (t = 0; t < 6; ++t) mm_tick(&world, &b, idle);
        mm_tick(&world, &b, up); expect_samus_box(&b, MM_BOX_STAND);
        assert(b.y + b.hitbox.bottom * MM_UNIT == foot);
        mm_tick(&world, &b, jump);
        for (t = 0; t < 6; ++t) mm_tick(&world, &b, (MmInput){.jump_held = 1});
        expect_samus_box(&b, MM_BOX_JUMP);
        mm_tick(&world, &b, (MmInput){.aim_y = 1, .jump_held = 1});
        expect_samus_box(&b, MM_BOX_AIR_DOWN);
        mm_tick(&world, &b, (MmInput){.jump_held = 1});
        expect_samus_box(&b, MM_BOX_JUMP);
        for (t = 0; t < 150 && !b.grounded; ++t) mm_tick(&world, &b, idle);
        expect_samus_box(&b, MM_BOX_STAND);
        assert(b.grounded && b.y + b.hitbox.bottom * MM_UNIT == foot);
        for (t = 0; t < 12; ++t) mm_tick(&world, &b, (MmInput){.axis = side ? -1 : 1});
        mm_tick(&world, &b, (MmInput){.axis = side ? -1 : 1, .jump_pressed = 1, .jump_held = 1});
        mm_tick(&world, &b, (MmInput){.jump_held = 1});
        expect_samus_box(&b, MM_BOX_SPIN);
        mm_tick(&world, &b, (MmInput){.shoot_pressed = 1, .shoot_held = 1, .jump_held = 1});
        expect_samus_box(&b, MM_BOX_JUMP);
        assert(!mm_blocked(&world, &b, mm_pixel(b.x), mm_pixel(b.y)));
    }
    puts("PASS production Samus boxes match archived original radii; grounded feet, air transitions and both facings");
}

static void samus_jump_measure(void) {
    MmBody b;
    int ground, apex, air = 1;
    reset(); floor_at(30);
    mm_samus_init(&b, 100, 192); mm_tick(&world, &b, idle);
    ground = apex = b.y;
    mm_tick(&world, &b, (MmInput){.jump_pressed = 1, .jump_held = 1});
    while (!b.grounded && air < 300) {
        mm_tick(&world, &b, (MmInput){.jump_held = 1});
        air += !b.grounded;
        if (b.y < apex) apex = b.y;
    }
    printf("Production Samus jump: apex %d px, %d ticks airborne\n", (ground - apex) / MM_UNIT, air);
    assert((ground - apex) / MM_UNIT == 111 && air == 92 && b.y == ground);
}

static void samus_tunnels(void) {
    MmBody b;
    MmInput down = {.aim_y = 1, .down_pressed = 1}, up = {.up_pressed = 1};
    int gap, x, y, t;
    for (gap = 2; gap <= 4; gap += 2) {
        reset(); floor_at(30);
        for (y = 0; y < 30 - gap; ++y) for (x = 10; x < 30; ++x) tiles[y * 64 + x] = 0;
        mm_samus_init(&b, 40, 192); mm_tick(&world, &b, idle);
        mm_tick(&world, &b, down); mm_tick(&world, &b, idle); mm_tick(&world, &b, down);
        for (t = 0; t < 25; ++t) mm_tick(&world, &b, (MmInput){.axis = 1});
        assert(b.ball && mm_pixel(b.x) > 90);
        mm_tick(&world, &b, up);
        assert(b.ball == (gap == 2));
        if (gap == 4) {
            expect_samus_box(&b, MM_BOX_CROUCH);
            for (t = 0; t < 6; ++t) mm_tick(&world, &b, idle);
            mm_tick(&world, &b, up);
            assert(b.crouching);
            mm_tick(&world, &b, (MmInput){.jump_pressed = 1, .jump_held = 1});
            assert(b.grounded && !b.jumped);
        }
        assert(!mm_blocked(&world, &b, mm_pixel(b.x), mm_pixel(b.y)));
    }
    /* Unspinning under a ceiling defers growth instead of entering solid tiles. */
    reset(); floor_at(30);
    tiles[13 * 64 + 14] = tiles[13 * 64 + 15] = 0;
    mm_samus_init(&b, 100, 100);
    b.hitbox = mm_samus_boxes[MM_BOX_SPIN]; b.spin_jumping = 1; b.pose = MM_POSE_SPIN;
    mm_tick(&world, &b, (MmInput){.shoot_pressed = 1, .shoot_held = 1});
    expect_samus_box(&b, MM_BOX_SPIN);
    assert(!mm_blocked(&world, &b, mm_pixel(b.x), mm_pixel(b.y)));
    for (t = 0; t < 30; ++t) {
        mm_tick(&world, &b, (MmInput){.axis = 1});
        assert(!mm_blocked(&world, &b, mm_pixel(b.x), mm_pixel(b.y)));
    }
    expect_samus_box(&b, b.grounded ? MM_BOX_STAND : MM_BOX_JUMP);
    puts("PASS production Samus: 14px ball tunnels, 32px crouch clearance, no clipping on blocked air expansion");
}

static void diagonal_controls(void)
{
    MmBody b;
    int side, down, crouch;
    reset(); floor_at(20);
    for (side = 0; side < 2; ++side) for (down = 0; down < 2; ++down)
        for (crouch = 0; crouch < 2; ++crouch) {
            mm_samus_init(&b, 100, 112);
            mm_tick(&world, &b, idle);
            b.facing_left = side;
            if (crouch) mm_tick(&world, &b, (MmInput){.aim_y = 1, .down_pressed = 1});
            mm_tick(&world, &b, (MmInput){.aim_diagonal = down ? 1 : -1});
            assert(b.aim == (down ? MM_AIM_DIAG_DOWN : MM_AIM_DIAG_UP));
            assert(b.crouching == crouch && !b.ball && !b.vx && b.facing_left == side);
            mm_tick(&world, &b, idle);
            assert(b.aim == MM_AIM_FORWARD && b.crouching == crouch);
        }
    puts("PASS six-button diagonal aim: both facings, stand/crouch, release without movement");
}

/* Etapa 7.1: status bar cells. A new game shows ENERGY 99 without tanks and the missile icon
   with its count; the super icon stays hidden until supers exist. */
/* Mini-map: only explored cells show, with their walls, and a room smaller on the map holds Samus inside. */
static void minimap(void) {
    static unsigned char walls[MM_MAP_ROWS][MM_MAP_COLUMNS];
    unsigned char explored[MM_MAP_BYTES] = {0}, cells[MM_MINIMAP_ROWS][MM_MINIMAP_COLUMNS];
    MmWorldNode node = {0, 0, 2, 1, 62, 0, 0, 0, 0};
    int c, r, x, y;
    memset(walls, MM_MAP_NONE, sizeof walls);
    walls[0][62] = 13; walls[0][63] = 14;
    mm_map_cell(&node, 255, 100, &c, &r); assert(c == 62 && r == 0);
    mm_map_cell(&node, 1200, 1200, &c, &r); assert(c == 63 && r == 0);
    mm_map_cell(&node, -5, -5, &c, &r); assert(c == 62 && r == 0);
    mm_map_explore(explored, 63, 0);
    assert(mm_map_explored(explored, 63, 0) && !mm_map_explored(explored, 62, 0));
    mm_minimap((const unsigned char (*)[MM_MAP_COLUMNS])walls, explored, 0, 63, 0, cells);
    for (y = 0; y < MM_MINIMAP_ROWS; ++y) for (x = 0; x < MM_MINIMAP_COLUMNS; ++x)
        assert(cells[y][x] == (x == 2 && y == 1 ? MM_HUD_MAP_ROOM + 14 : MM_HUD_MAP_EMPTY));
    mm_minimap((const unsigned char (*)[MM_MAP_COLUMNS])walls, explored, 1, 63, 0, cells);
    assert(cells[1][1] == MM_HUD_MAP_REVEALED + 13 && cells[1][2] == MM_HUD_MAP_ROOM + 14);
    assert(!mm_map_explored(explored, 62, 0) && cells[1][0] == MM_HUD_MAP_EMPTY);
    mm_map_explore(explored, 62, 0);
    mm_minimap((const unsigned char (*)[MM_MAP_COLUMNS])walls, explored, 1, 63, 0, cells);
    assert(cells[1][1] == MM_HUD_MAP_ROOM + 13);
    puts("PASS mini-map: explored cells with their walls, edges of the map, room held in its cells");
}

static void hud_cells(void) {
    unsigned char cells[MM_HUD_ICON_ROWS][MM_HUD_COLUMNS];
    MmHudState s = {MM_START_ENERGY, MM_START_ENERGY, MM_START_MISSILES, MM_START_MISSILES, 0, 0, MM_WEAPON_BEAM};
    int i;
    mm_hud_cells(&s, cells);
    for (i = 0; i < 4; ++i) assert(cells[3][MM_HUD_ENERGY_COLUMN + i] == MM_HUD_ENERGY + i);
    assert(cells[3][MM_HUD_ENERGY_DIGITS_COLUMN] == MM_HUD_DIGIT0 + 9 &&
           cells[3][MM_HUD_ENERGY_DIGITS_COLUMN + 1] == MM_HUD_DIGIT0 + 9);
    for (i = 0; i < MM_HUD_MAX_TANKS; ++i) assert(cells[2][MM_HUD_TANK_COLUMN + i] == MM_HUD_BLANK);
    assert(cells[1][MM_HUD_MISSILE_COLUMN] == MM_HUD_MISSILE_OFF &&
           cells[1][MM_HUD_MISSILE_COLUMN + 2] == MM_HUD_MISSILE_OFF + 2 &&
           cells[2][MM_HUD_MISSILE_COLUMN + 2] == MM_HUD_MISSILE_OFF + 5);
    assert(cells[3][MM_HUD_MISSILE_COUNT_COLUMN] == MM_HUD_DIGIT0 &&
           cells[3][MM_HUD_MISSILE_COUNT_COLUMN + 1] == MM_HUD_DIGIT0 &&
           cells[3][MM_HUD_MISSILE_COUNT_COLUMN + 2] == MM_HUD_DIGIT0 + 5);
    for (i = 0; i < 4; ++i) assert(cells[1][MM_HUD_SUPER_COLUMN + i] == MM_HUD_BLANK &&
                                   cells[2][MM_HUD_SUPER_COLUMN + i] == MM_HUD_BLANK);
    /* Selected missiles light up; a granted super shows its icon and two digits. */
    s.selected = MM_WEAPON_MISSILE; s.supers = 1;
    mm_hud_cells(&s, cells);
    assert(cells[1][MM_HUD_MISSILE_COLUMN] == MM_HUD_MISSILE_ON &&
           cells[1][MM_HUD_SUPER_COLUMN] == MM_HUD_SUPER_OFF &&
           cells[2][MM_HUD_SUPER_COLUMN + 1] == MM_HUD_SUPER_OFF + 3 &&
           cells[3][MM_HUD_SUPER_COUNT_COLUMN] == MM_HUD_DIGIT0 &&
           cells[3][MM_HUD_SUPER_COUNT_COLUMN + 1] == MM_HUD_DIGIT0 + 1);
    s.selected = MM_WEAPON_SUPER;
    mm_hud_cells(&s, cells);
    assert(cells[1][MM_HUD_MISSILE_COLUMN] == MM_HUD_MISSILE_OFF && cells[1][MM_HUD_SUPER_COLUMN] == MM_HUD_SUPER_ON);
    /* 2 tanks + 99: 250 energy fills two squares and shows 50; 150 fills one. */
    s.energy_max = 299; s.energy = 250;
    mm_hud_cells(&s, cells);
    assert(cells[2][MM_HUD_TANK_COLUMN] == MM_HUD_TANK_FULL && cells[2][MM_HUD_TANK_COLUMN + 1] == MM_HUD_TANK_FULL &&
           cells[2][MM_HUD_TANK_COLUMN + 2] == MM_HUD_BLANK &&
           cells[3][MM_HUD_ENERGY_DIGITS_COLUMN] == MM_HUD_DIGIT0 + 5 &&
           cells[3][MM_HUD_ENERGY_DIGITS_COLUMN + 1] == MM_HUD_DIGIT0);
    s.energy = 150;
    mm_hud_cells(&s, cells);
    assert(cells[2][MM_HUD_TANK_COLUMN] == MM_HUD_TANK_FULL && cells[2][MM_HUD_TANK_COLUMN + 1] == MM_HUD_TANK_EMPTY);
    /* Tanks stop at one row; negative energy reads 00; the layout never overlaps. */
    s.energy_max = 1499; s.energy = -5;
    mm_hud_cells(&s, cells);
    assert(cells[2][MM_HUD_TANK_COLUMN + MM_HUD_MAX_TANKS - 1] == MM_HUD_TANK_EMPTY &&
           cells[2][MM_HUD_TANK_COLUMN + MM_HUD_MAX_TANKS] == MM_HUD_BLANK &&
           cells[3][MM_HUD_ENERGY_DIGITS_COLUMN] == MM_HUD_DIGIT0 &&
           cells[3][MM_HUD_ENERGY_DIGITS_COLUMN + 1] == MM_HUD_DIGIT0);
    assert(MM_HUD_TANK_COLUMN + MM_HUD_MAX_TANKS <= MM_HUD_MISSILE_COLUMN &&
           MM_HUD_ENERGY_DIGITS_COLUMN + 2 <= MM_HUD_MISSILE_COLUMN &&
           MM_HUD_MISSILE_COUNT_COLUMN + 3 <= MM_HUD_SUPER_COLUMN &&
           MM_HUD_SUPER_COUNT_COLUMN + 2 <= MM_HUD_COLUMNS && MM_HUD_TILE_COUNT == 122);
    /* A frame may skip the rebuild only when no field that feeds the cells differs. */
    {
        MmHudState a = {99, 199, 5, 10, 2, 5, MM_WEAPON_BEAM}, b = a;
        short *fields_a[7] = {&a.energy, &a.energy_max, &a.missiles, &a.missiles_max, &a.supers, &a.supers_max, &a.selected};
        short *fields_b[7] = {&b.energy, &b.energy_max, &b.missiles, &b.missiles_max, &b.supers, &b.supers_max, &b.selected};
        assert(mm_hud_state_equal(&a, &b));
        for (i = 0; i < 7; ++i) {
            ++*fields_b[i];
            assert(!mm_hud_state_equal(&a, &b));
            --*fields_b[i];
            assert(mm_hud_state_equal(&a, &b) && fields_a[i] != fields_b[i]);
        }
    }
    puts("PASS HUD: energy digits and tanks, ammo icons lit by selection, counts, hidden empty bins");
}

static void items(void) {
    MmProgress p; MmHealth h; MmWeapon w; int kind;
    MmItem tank = {MM_ITEM_ENERGY_TANK, 31, 100, 100}, missiles = {MM_ITEM_MISSILE_TANK, 0, 0, 0};
    mm_progress_init(&p); mm_health_init(&h); mm_weapon_init(&w);
    w.missiles = w.missiles_max = 0;
    assert(!mm_item_touched(&tank, (MmRect){84, 100, 100, 116}) && mm_item_touched(&tank, (MmRect){84, 115, 101, 130}));
    /* A tank counts once, and the highest flag does not disturb the others. */
    h.energy = 10;
    assert(mm_item_collect(&p, &tank, &h, &w) && h.energy == 199 && h.energy_max == 199);
    h.energy = 10;
    assert(!mm_item_collect(&p, &tank, &h, &w) && h.energy == 10 && h.energy_max == 199);
    assert(mm_item_collected(&p, 31) && !mm_item_collected(&p, 0) && !mm_item_collected(&p, 30));
    assert(mm_item_collect(&p, &missiles, &h, &w) && w.missiles == 5 && w.missiles_max == 5 && !w.supers_max);
    /* Upgrades add only their own ability. */
    for (kind = MM_ITEM_MORPH_BALL; kind < MM_ITEM_COUNT; ++kind) {
        MmItem item = {kind, kind, 0, 0}; int other;
        assert(!mm_has(&p, kind) && mm_item_collect(&p, &item, &h, &w) && mm_has(&p, kind));
        for (other = kind + 1; other < MM_ITEM_COUNT; ++other) assert(!mm_has(&p, other));
    }
    puts("PASS items: collected once, tanks raise and fill, upgrades add their own ability");
}

/* Charge, ice and wave: when each shot leaves, its damage, what stops it and what it does to an enemy. */
static void beam_upgrades(void) {
    static unsigned char room[32 * 64];
    MmWorld flat = {room, rows_64, 64, 32, 0, 0};
    MmCamera camera = {0, 0};
    MmBody b; MmWeapon w; MmProgress p; MmHealth h; MmEnemyPool pool; MmEnemy *e;
    static const int damage[4] = {20, 30, 50, 60};
    int i, k, shots, low, high;
    memset(room, 1, sizeof room);
    for (i = 0; i < 32; ++i) room[i * 64 + 24] = 0; /* A thin wall at x 192..199. */
    mm_samus_init(&b, 100, 100);
    mm_health_init(&h);
    for (k = 0; k < 4; ++k) {
        mm_weapon_init(&w); mm_progress_init(&p);
        p.abilities |= (k & 1 ? 1 << MM_ITEM_ICE : 0) | (k & 2 ? 1 << MM_ITEM_WAVE : 0) | 1 << MM_ITEM_CHARGE;
        mm_progress_apply(&p, &b, &w);
        /* One shot on the press; holding on only charges, and letting go early shoots nothing. */
        for (i = shots = 0; i < 40; ++i) {
            mm_weapon_tick(&w, &flat, &b, (MmInput){.shoot_pressed = !i, .shoot_held = 1}, camera, 30, 24);
            shots += w.fired;
            if (w.fired) assert(w.fired_beam == k << 1);
            if (!i) assert(w.beams[0].damage == damage[k]);
        }
        assert(shots == 1 && w.charge == 39);
        mm_weapon_tick(&w, &flat, &b, (MmInput){0}, camera, 30, 24);
        assert(!w.fired && !w.charge);
        for (i = 0; i < 80; ++i) mm_weapon_tick(&w, &flat, &b, (MmInput){.shoot_pressed = !i, .shoot_held = 1}, camera, 30, 24);
        assert(w.charge == MM_CHARGE_TICKS);
        mm_weapon_tick(&w, &flat, &b, (MmInput){0}, camera, 30, 24);
        assert(w.fired && !w.charge && w.fired_beam == (k << 1 | MM_BEAM_CHARGED));
        for (i = 0; i < MM_BEAM_COUNT && !(w.beams[i].beam & MM_BEAM_CHARGED && w.beams[i].active); ++i) {}
        assert(i < MM_BEAM_COUNT && w.beams[i].damage == damage[k] * 3);
        /* The ball loses its charge. */
        w.charge = MM_CHARGE_TICKS; b.ball = 1;
        mm_weapon_tick(&w, &flat, &b, (MmInput){0}, camera, 30, 24);
        assert(!w.fired && !w.charge); b.ball = 0;
        /* Only the wave crosses the wall, swinging around its line. */
        mm_weapon_clear_shots(&w); low = high = 0;
        for (i = 0; i < 24; ++i) {
            int x, y;
            mm_weapon_tick(&w, &flat, &b, (MmInput){.shoot_pressed = !i, .shoot_held = !i}, camera, 30, 24);
            if (!w.beams[0].active) break;
            mm_beam_point(&w.beams[0], &x, &y);
            y -= mm_pixel(w.beams[0].y);
            if (y < low) low = y;
            if (y > high) high = y;
        }
        assert((k & 2) ? i == 24 && low == -12 && high == 12 : i < 24 && !low && !high);
    }
    /* Ice: the deadly blow freezes, a frozen enemy stands still, and the next deadly blow kills. */
    mm_enemy_pool_init(&pool); mm_enemy_spawn(&pool, MM_ENEMY_RIPPER, 80, 40, 0); e = &pool.enemies[0];
    assert(!mm_enemy_hurt(e, 30, 1) && e->health == 170 && e->frozen == MM_FREEZE_TICKS);
    i = e->x; mm_enemy_tick(&flat, &b, &pool, 0); assert(e->x == i && e->frozen == MM_FREEZE_TICKS - 1);
    e->frozen = 0; e->health = 10;
    assert(!mm_enemy_hurt(e, 30, 1) && e->health == 10 && e->active);
    assert(mm_enemy_hurt(e, 30, 1) && !e->active);
    e->active = 1; e->health = 10; assert(mm_enemy_hurt(e, 10, 0));
    puts("PASS beams: charge timing, damages, wave through walls, ice freezes before it kills");
}

/* The Space Jump jumps again only in a spin that falls neither too slowly nor too fast. */
static void space_jump(void) {
    static unsigned char room[128 * 64];
    MmWorld tall = {room, rows_64, 64, 128, 0, 0};
    MmBody b; MmProgress p; MmWeapon w; int own, i, jumps, best;
    memset(room, 1, sizeof room); memset(room + 120 * 64, 0, 8 * 64);
    mm_weapon_init(&w);
    for (own = 0; own < 2; ++own) {
        mm_progress_init(&p); if (own) p.abilities |= 1 << MM_ITEM_SPACE_JUMP;
        mm_samus_init(&b, 100, 120 * 8 - 48); mm_progress_apply(&p, &b, &w);
        for (i = 0; i < 10; ++i) mm_tick(&tall, &b, (MmInput){.axis = 1});
        for (i = jumps = 0, best = b.y; i < 200; ++i) {
            int fast = b.vy, press = !i || (b.vy >= MM_SPACE_JUMP_MIN && !b.grounded);
            mm_tick(&tall, &b, (MmInput){.axis = !i, .jump_pressed = press, .jump_held = 1});
            if (b.space_jumped) { ++jumps; assert(fast >= MM_SPACE_JUMP_MIN && fast <= MM_SPACE_JUMP_MAX && b.vy < 0); }
            if (b.y < best) best = b.y;
        }
        assert(own ? jumps >= 2 && b.spin_jumping : !jumps && b.grounded);
    }
    /* Too fast, too slow, or without a spin: nothing. */
    for (i = 0; i < 3; ++i) {
        mm_samus_init(&b, 100, 200); mm_progress_apply(&p, &b, &w);
        b.spin_jumping = i != 2; b.vy = i == 0 ? MM_SPACE_JUMP_MAX + 1 : i == 1 ? MM_SPACE_JUMP_MIN - 40 : MM_SPACE_JUMP_MIN;
        mm_tick(&tall, &b, (MmInput){.jump_pressed = 1, .jump_held = 1});
        assert(!b.space_jumped && b.vy > 0);
    }
    puts("PASS space jump: again and again in a spin, within its falling speeds");
}

/* A flat room 64 tiles wide, floor on row 24. */
static void bombs(void) {
    static unsigned char room[32 * 64];
    MmWorld flat = {room, rows_64, 64, 32, 0, 0};
    MmBody b; MmBombs pool; MmProgress p; MmWeapon w; int i, feet, top, high, x;
    mm_weapon_init(&w);
    memset(room, 1, sizeof room); memset(room + 24 * 64, 0, 8 * 64);
    /* Height of a held jump without and with the boots. */
    mm_progress_init(&p);
    for (high = top = 0; high < 2; ++high) {
        int best = 1 << 30;
        mm_samus_init(&b, 200, 24 * 8 - 48);
        if (high) p.abilities |= 1 << MM_ITEM_HIGH_JUMP;
        mm_progress_apply(&p, &b, &w);
        for (i = 0; i < 5; ++i) mm_tick(&flat, &b, (MmInput){0});
        for (i = 0; i < 100; ++i) {
            mm_tick(&flat, &b, (MmInput){.jump_pressed = !i, .jump_held = 1});
            if (b.y < best) best = b.y;
        }
        assert(high ? best < top - 40 * MM_UNIT : best > 0);
        top = best;
    }
    assert(mm_damage_taken(&p, 15) == 15);
    p.abilities |= 1 << MM_ITEM_VARIA;
    assert(mm_damage_taken(&p, 15) == 8 && mm_damage_taken(&p, 1) == 1);
    /* Without the ball ability down only crouches. */
    p.abilities = 0; mm_samus_init(&b, 200, 24 * 8 - 48); mm_progress_apply(&p, &b, &w);
    for (i = 0; i < 30; ++i) mm_tick(&flat, &b, (MmInput){.down_pressed = i % 8 == 5, .aim_y = i % 8 == 5});
    assert(!b.ball && b.crouching);
    /* Only a ball lays bombs, never more than the pool, and each goes off once. */
    mm_bombs_init(&pool);
    mm_bombs_tick(&pool, &b, 1); assert(!pool.laid);
    mm_progress_init(&p); p.abilities |= 1 << MM_ITEM_MORPH_BALL;
    mm_progress_apply(&p, &b, &w);
    mm_tick(&flat, &b, (MmInput){.down_pressed = 1, .aim_y = 1});
    for (i = 0; i < 10; ++i) mm_tick(&flat, &b, (MmInput){0});
    assert(b.ball && b.grounded);
    feet = b.y; x = b.x;
    mm_bombs_tick(&pool, &b, 1); assert(pool.laid);
    mm_bombs_tick(&pool, &b, 1); assert(!pool.laid);
    for (i = 0, high = 0, top = feet; i < 200; ++i) {
        int k;
        mm_tick(&flat, &b, (MmInput){0});
        mm_bombs_tick(&pool, &b, 0);
        for (k = 0; k < MM_BOMB_MAX; ++k) high += mm_bomb_bursting(&pool.bombs[k]);
        if (b.y < top) top = b.y;
        if (i < MM_BOMB_FUSE_TICKS - 3) assert(b.y == feet && b.grounded);
    }
    /* 2.75 px/tick against 28/256 of gravity: about 34 px straight up, though jump is not held. */
    assert(high == 1 && feet - top > 30 * MM_UNIT && feet - top < 38 * MM_UNIT);
    assert(b.ball && b.grounded && b.y == feet && b.x == x);
    for (i = 0, high = 0; i < MM_BOMB_COOLDOWN * MM_BOMB_MAX + 5; ++i) { mm_bombs_tick(&pool, &b, 1); high += pool.laid; }
    assert(high == MM_BOMB_MAX);
    /* A bomb beside the ball throws it away from itself; one out of reach does nothing. */
    mm_bombs_init(&pool);
    pool.bombs[0] = (MmBomb){mm_pixel(b.x) + 28, mm_pixel(b.y) + 41, 1, 0};
    x = b.x; mm_bombs_tick(&pool, &b, 0);
    for (i = 0; i < 20; ++i) mm_tick(&flat, &b, (MmInput){0});
    assert(b.x < x - 4 * MM_UNIT && b.y < feet);
    for (i = 0; i < 60; ++i) mm_tick(&flat, &b, (MmInput){0});
    pool.bombs[0] = (MmBomb){mm_pixel(b.x) + 60, mm_pixel(b.y) + 41, 1, 0};
    mm_bombs_tick(&pool, &b, 0); mm_tick(&flat, &b, (MmInput){0});
    assert(b.grounded);
    puts("PASS upgrades: high jump, Varia, morph gating, bombs and the bomb jump");
}

static void blocks(void) {
    unsigned char room[16 * 16], broken[MM_BLOCK_MAX] = {0};
    const MmBlock set[] = {{MM_BLOCK_BOMB, {32, 0, 48, 16}}, {MM_BLOCK_SHOT, {48, 0, 64, 16}}, {MM_BLOCK_BOMB, {32, 16, 48, 32}}};
    MmWorld flat = {room, rows_16, 16, 16, 0, 0, broken};
    MmRect left = {30, 4, 34, 8}, middle = {40, 8, 56, 24}; int x, y, i;
    memset(room, 1, sizeof room);
    for (i = 0; i < 3; ++i)
        for (y = set[i].box.top / 8; y < set[i].box.bottom / 8; ++y)
            for (x = set[i].box.left / 8; x < set[i].box.right / 8; ++x) room[y * 16 + x] = (unsigned char)(MM_TILE_BLOCK + i);
    assert(mm_rect_blocked(&flat, left));
    assert(mm_block_hit(set, 3, broken, 0, left, MM_SHOT_SUPER) == -1 && mm_rect_blocked(&flat, left));
    assert(mm_block_hit(set, 3, broken, 0, left, MM_SHOT_BOMB) == 0 && !mm_rect_blocked(&flat, left));
    assert(mm_block_hit(set, 3, broken, 0, left, MM_SHOT_BOMB) == -1);
    assert(mm_rect_blocked(&flat, middle));
    assert(mm_block_hit(set, 3, broken, 1, middle, MM_SHOT_BOMB) == 1 && mm_block_hit(set, 3, broken, 2, middle, MM_SHOT_BOMB) == 2);
    assert(!mm_rect_blocked(&flat, middle));
    flat.broken = 0; assert(mm_rect_blocked(&flat, middle)); /* A room without flags keeps its blocks. */
    for (i = MM_SHOT_BEAM; i <= MM_SHOT_BOMB; ++i)
        assert(mm_block_breaks(MM_BLOCK_SHOT, i) && mm_block_breaks(MM_BLOCK_MISSILE, i) == (i == MM_SHOT_MISSILE) &&
               mm_block_breaks(MM_BLOCK_SUPER, i) == (i == MM_SHOT_SUPER) && !mm_block_breaks(MM_BLOCK_STATUE, i));
    puts("PASS blocks: solid until their weapon breaks them, then open");
}

/* How many of the 255 random numbers give each kind. */
static void drop_counts(MmDropPool *pool, int enemy, const MmHealth *h, const MmWeapon *w, int counts[MM_DROP_KIND_COUNT]) {
    int random;
    memset(counts, 0, MM_DROP_KIND_COUNT * sizeof *counts);
    for (random = 1; random < 256; ++random) ++counts[mm_drop_roll(pool, enemy, random | 0x300, h, w)];
}

static void enemy_values(int kind, int health, int damage, int width, int height) {
    const MmEnemyDef *d = &mm_enemy_defs[kind];
    assert(d->health == health && d->damage == damage && !d->hitbox.left && !d->hitbox.top);
    assert(d->hitbox.right == width && d->hitbox.bottom == height);
}

/* The enemies of the shafts: the Mellow circles and dives, the Rio swoops from the ceiling and returns to it,
   the Kihunter swoops, loses its wings, hops and spits acid. Centres given to the spawn as corners. */
static void enemy_shaft(void) {
    MmEnemyPool pool;
    MmEnemy *e = &pool.enemies[0];
    MmBody player;
    int i, x, y, seen = 0;
    enemy_values(MM_ENEMY_MELLOW, 9, 8, 16, 8);
    enemy_values(MM_ENEMY_RIO, 45, 15, 32, 14);
    enemy_values(MM_ENEMY_SCISER, 200, 120, 16, 16);
    enemy_values(MM_ENEMY_KIHUNTER, 60, 20, 16, 36);
    enemy_values(MM_ENEMY_ZEBBO, 30, 20, 16, 16);
    {
        MmRect view = {0, 0, 256, 224};
        reset();
        mm_enemy_pool_init(&pool);
        assert(mm_enemy_spawn(&pool, MM_ENEMY_ZEBBO, 128, 176, 0) == 0);
        mm_samus_init(&player, 52, 112);
        mm_enemy_tick(&world, &player, &pool, &view);
        assert(!e->awake);
        mm_samus_init(&player, 53, 112);
        mm_enemy_tick(&world, &player, &pool, &view);
        assert(e->awake && e->facing_left);
        for (i = 0; i < 46; ++i) mm_enemy_tick(&world, &player, &pool, &view);
        assert(e->state == MM_ENEMY_STATE_ATTACK && mm_pixel(e->y) == 130);
        mm_enemy_tick(&world, &player, &pool, &view);
        assert(mm_pixel(e->x) == 126);
        for (i = 0; i < 71; ++i) mm_enemy_tick(&world, &player, &pool, &view);
        assert(!e->awake && e->timer == 48 && e->x == e->home_x);
        for (i = 0; i < 48; ++i) mm_enemy_tick(&world, &player, &pool, &view);
        assert(!e->awake);
        mm_samus_init(&player, 150, 112);
        mm_enemy_tick(&world, &player, &pool, &view);
        assert(e->awake && !e->facing_left);
        assert(mm_enemy_hurt(e, 30, 0));
        for (i = 0; i < 80; ++i) mm_enemy_tick(&world, &player, &pool, &view);
        assert(!e->active); /* The drop has not been collected yet. */
        mm_zebbo_respawn(e);
        for (i = 0; i < 63; ++i) mm_enemy_tick(&world, &player, &pool, &view);
        assert(!e->active);
        mm_enemy_tick(&world, &player, &pool, &view);
        assert(e->active && !e->awake && e->health == 30 && e->x == e->home_x && e->y == e->home_y);
    }

    reset(); floor_at(30);
    mm_enemy_pool_init(&pool);
    assert(mm_enemy_spawn(&pool, MM_ENEMY_MELLOW, 200, 80, 0) == 0);
    mm_samus_init(&player, 400, 160); /* Far: it goes round and comes back. */
    x = e->x; y = e->y;
    for (i = 0; i < 32; ++i) {
        mm_enemy_tick(&world, &player, &pool, NULL);
        assert(mm_pixel(e->x) > 180 && mm_pixel(e->x) < 220 && mm_pixel(e->y) > 60 && mm_pixel(e->y) < 100);
    }
    assert(e->x >= x - 2 * MM_UNIT && e->x <= x + 2 * MM_UNIT && e->y >= y - 2 * MM_UNIT && e->y <= y + 2 * MM_UNIT);
    mm_samus_init(&player, 240, 160);
    for (i = 0; i < 200; ++i) {
        mm_enemy_tick(&world, &player, &pool, NULL);
        if (e->state == MM_MELLOW_DIVE) seen |= 1;
        if (e->state == MM_MELLOW_BACK) seen |= 2;
    }
    assert(seen == 3);

    mm_enemy_pool_init(&pool);
    assert(mm_enemy_spawn(&pool, MM_ENEMY_RIO, 200, 40, 0) == 0);
    mm_samus_init(&player, 500, 200);
    for (i = 0; i < 30; ++i) mm_enemy_tick(&world, &player, &pool, NULL);
    assert(e->state == MM_RIO_WAIT && mm_pixel(e->y) == 40);
    mm_samus_init(&player, 280, 200);
    mm_enemy_tick(&world, &player, &pool, NULL);
    assert(e->state == MM_RIO_SWOOP && e->vx == MM_RIO_VX && pool.events == MM_ENEMY_SWOOPED);
    seen = 0;
    for (i = 0; i < 600 && e->state != MM_RIO_LAND; ++i) {
        mm_enemy_tick(&world, &player, &pool, NULL);
        if (e->state == MM_RIO_HOVER) seen = 1;
        assert(!mm_rect_blocked(&world, mm_enemy_rect(e)));
        if (seen) mm_samus_init(&player, 280, 16); /* She is above it now: it goes back up. */
    }
    assert(seen && e->state == MM_RIO_LAND);

    /* A beam does half, missiles and supers double, bombs nothing; wingless at 32 of health. */
    mm_enemy_pool_init(&pool);
    reset(); floor_at(14);
    assert(mm_enemy_spawn(&pool, MM_ENEMY_KIHUNTER, 100, 60, 0) == 0);
    assert(mm_enemy_damage(e, MM_SHOT_BEAM, 20) == 10 && mm_enemy_damage(e, MM_SHOT_MISSILE, 100) == 200);
    assert(mm_enemy_damage(e, MM_SHOT_SUPER, 300) == 600 && mm_enemy_damage(e, MM_SHOT_BOMB, 30) == 0);
    mm_samus_init(&player, 500, 160);
    y = mm_pixel(e->y);
    for (i = 0; i < 200; ++i) {
        mm_enemy_tick(&world, &player, &pool, NULL);
        assert(e->state == MM_KIHUNTER_FLY && mm_pixel(e->y) >= y - MM_KIHUNTER_RANGE - 1 && mm_pixel(e->y) <= y + MM_KIHUNTER_RANGE);
    }
    mm_samus_init(&player, mm_pixel(e->x) + 60, 160);
    mm_enemy_tick(&world, &player, &pool, NULL);
    assert(e->state == MM_KIHUNTER_SWOOP);
    for (i = 0; i < 300 && e->state != MM_KIHUNTER_FLY; ++i) mm_enemy_tick(&world, &player, &pool, NULL);
    assert(e->state == MM_KIHUNTER_FLY);

    mm_samus_init(&player, mm_pixel(e->x) + 40, 160);
    mm_enemy_hurt(e, 30, 0);
    assert(e->holding && e->rest == 1 && e->state == MM_KIHUNTER_FALL);
    { /* Its wings: down to the left, then down to the right, through the ROM's arcs, even while it is frozen. */
        MmEnemy before = *e;
        reset();
        e->frozen = 100;
        for (i = 0; i < MM_WINGS_ARC_TICKS; ++i) mm_enemy_tick(&world, &player, &pool, NULL);
        assert(e->home_x == before.home_x - 34 * MM_UNIT && e->home_y == before.home_y + 14 * MM_UNIT);
        for (i = 0; i < MM_WINGS_ARC_TICKS; ++i) mm_enemy_tick(&world, &player, &pool, NULL);
        assert(e->home_x == before.home_x - MM_UNIT && e->home_y == before.home_y + 28 * MM_UNIT && e->rest == 1);
        *e = before; floor_at(14);
    }
    seen = 0;
    for (i = 0; i < 600; ++i) {
        mm_enemy_tick(&world, &player, &pool, NULL);
        assert(!mm_rect_blocked(&world, mm_enemy_rect(e)));
        if (e->state == MM_KIHUNTER_SPIT) seen |= 1;
        if (pool.events & MM_ENEMY_ACID) seen |= 2;
    }
    assert(seen == 3 && !e->rest);

    /* The acid waits at the mouth, arcs, splashes on the floor and goes away. */
    mm_enemy_pool_init(&pool);
    reset(); floor_at(28);
    assert(mm_enemy_spawn(&pool, MM_ENEMY_KIHUNTER, 100, 188, 0) == 0);
    mm_enemy_hurt(e, 30, 0);
    mm_samus_init(&player, mm_pixel(e->x) + 40, 180);
    for (i = 0; i < 300 && !pool.flying; ++i) mm_enemy_tick(&world, &player, &pool, NULL);
    assert(pool.fireballs[0].active && pool.fireballs[0].kind == MM_THROWN_ACID && pool.fireballs[0].vx == MM_ACID_SPEED);
    x = pool.fireballs[0].x;
    mm_enemy_tick(&world, &player, &pool, NULL);
    assert(pool.fireballs[0].x == x);
    seen = 0;
    for (i = 0; i < 110; ++i) {
        mm_enemy_tick(&world, &player, &pool, NULL);
        if (pool.fireballs[0].active && pool.fireballs[0].kind == MM_THROWN_SPLASH) seen = 1;
    }
    assert(seen && !pool.fireballs[0].active);
}

static void drops(void) {
    MmDropPool pool; MmHealth h; MmWeapon w; MmRect touch = {110, 110, 130, 130}, away = {137, 110, 150, 130};
    int i, n[MM_DROP_KIND_COUNT];
    mm_drop_init(&pool); mm_health_init(&h); mm_weapon_init(&w);
    /* Full of everything: nothing comes. */
    w.missiles = w.missiles_max = 5; w.supers = w.supers_max = 0;
    drop_counts(&pool, MM_ENEMY_ZOOMER, &h, &w, n);
    assert(n[MM_DROP_NOTHING] == 255);
    /* Missing energy and missiles: 55, 25 and 170 of 255, the share of the supers spread among them. */
    h.energy = 60; w.missiles = 0;
    drop_counts(&pool, MM_ENEMY_ZOOMER, &h, &w, n);
    assert(n[MM_DROP_ENERGY] == 56 && n[MM_DROP_BIG_ENERGY] == 25 && n[MM_DROP_MISSILE] == 173 && n[MM_DROP_SUPER] == 0);
    /* With supers to take, all the chances are the ones of the table; the Skree often leaves nothing. */
    w.supers_max = 5;
    drop_counts(&pool, MM_ENEMY_SKREE, &h, &w, n);
    assert(n[MM_DROP_ENERGY] == 20 && n[MM_DROP_BIG_ENERGY] == 3 && n[MM_DROP_SUPER] == 5 && n[MM_DROP_MISSILE] >= 85 && n[MM_DROP_MISSILE] <= 87);
    /* Below 30 only energy comes, and it goes on until she has 50. */
    h.energy = 29;
    drop_counts(&pool, MM_ENEMY_SKREE, &h, &w, n);
    assert(n[MM_DROP_ENERGY] + n[MM_DROP_BIG_ENERGY] >= 254 && !n[MM_DROP_MISSILE] && !n[MM_DROP_SUPER]);
    h.energy = 49; drop_counts(&pool, MM_ENEMY_WAVER, &h, &w, n); assert(!n[MM_DROP_MISSILE]);
    h.energy = 50; drop_counts(&pool, MM_ENEMY_WAVER, &h, &w, n); assert(n[MM_DROP_MISSILE]);
    /* Taken from 16 px away; amounts of 5, 20, 2 and 1, up to the capacities. */
    assert(mm_drop_spawn(&pool, MM_DROP_ENERGY, 120, 120) == 0 && mm_drop_spawn(&pool, MM_DROP_BIG_ENERGY, 120, 120) == 1);
    assert(mm_drop_spawn(&pool, MM_DROP_MISSILE, 120, 120) == 2 && mm_drop_spawn(&pool, MM_DROP_SUPER, 120, 120) == 3);
    assert(mm_drop_collect(&pool, away, &h, &w) == 0);
    w.missiles = 4;
    assert(mm_drop_collect(&pool, touch, &h, &w) == (1 << MM_DROP_ENERGY | 1 << MM_DROP_BIG_ENERGY | 1 << MM_DROP_MISSILE | 1 << MM_DROP_SUPER));
    assert(h.energy == 75 && w.missiles == 5 && w.supers == 1);
    away.left = 135;
    assert(mm_drop_spawn(&pool, MM_DROP_ENERGY, 120, 120) == 0 && mm_drop_collect(&pool, away, &h, &w));
    /* Drops expire; a full pool refuses more. */
    for (i = 0; i < MM_DROP_MAX; ++i) assert(mm_drop_spawn(&pool, MM_DROP_ENERGY, 0, 0) == i);
    assert(mm_drop_spawn(&pool, MM_DROP_ENERGY, 0, 0) == -1);
    for (i = 1; i < MM_DROP_LIFE_TICKS; ++i) mm_drop_tick(&pool);
    assert(pool.drops[0].active);
    mm_drop_tick(&pool);
    for (i = 0; i < MM_DROP_MAX; ++i) assert(!pool.drops[i].active);
    puts("PASS drops: original chances, low energy, reach, amounts, expiry, full pool");
}

static void effects(void) {
    MmEffects pool;
    int i, ended = 0, last = -1;
    mm_effects_init(&pool);
    assert(mm_effect_add(&pool, MM_EFFECT_DEATH, 10, 20, MM_ENEMY_SKREE) == 0);
    for (i = 0; !ended; ++i) {
        int frame = mm_effect_frame(&pool.effects[0]);
        assert(frame == last || frame == last + 1);
        last = frame;
        ended = mm_effects_tick(&pool);
    }
    assert(i == 31 && last == 5 && ended == 1 && pool.effects[0].enemy == MM_ENEMY_SKREE && pool.effects[0].kind == MM_EFFECT_NONE);
    /* An explosion takes the place of the oldest smoke; smoke waits for a free slot. */
    for (i = 0; i < MM_EFFECT_MAX; ++i) { assert(mm_effect_add(&pool, MM_EFFECT_SMOKE, 0, 0, 0) == i); if (i < 2) mm_effects_tick(&pool); }
    assert(mm_effect_add(&pool, MM_EFFECT_SMOKE, 0, 0, 0) == -1);
    assert(mm_effect_add(&pool, MM_EFFECT_EXPLOSION, 0, 0, 0) == 0);
    for (i = 0; i < 16; ++i) mm_effects_tick(&pool);
    for (i = 1; i < MM_EFFECT_MAX; ++i) assert(pool.effects[i].kind == MM_EFFECT_NONE);
    assert(pool.effects[0].kind == MM_EFFECT_EXPLOSION && mm_effect_frame(&pool.effects[0]) == 5);
    mm_effects_init(&pool);
    mm_effect_add(&pool, MM_EFFECT_SUPER_EXPLOSION, 0, 0, 0);
    for (i = 0; pool.live; ++i) { assert(mm_effect_frame(&pool.effects[0]) == i / 5); assert(!mm_effects_tick(&pool)); }
    assert(i == 30);
    {   /* The water: how long each lasts and its last drawing; a step may wait to start. */
        static const struct { short kind, ticks, last; } water[] = {{MM_EFFECT_SPLASH, 31, 8}, {MM_EFFECT_STEP, 12, 3}, {MM_EFFECT_BUBBLES, 40, 7}};
        int k, frame = 0;
        for (k = 0; k < 3; ++k) {
            mm_effect_add(&pool, water[k].kind, 0, 0, 0);
            for (i = 0; pool.live; ++i) { frame = mm_effect_frame(&pool.effects[0]); assert(!mm_effects_tick(&pool)); }
            assert(i == water[k].ticks && frame == water[k].last);
        }
        pool.effects[mm_effect_add(&pool, MM_EFFECT_STEP, 0, 0, 0)].age = -2;
        assert(mm_effect_frame(&pool.effects[0]) == 0);
        for (i = 0; pool.live; ++i) mm_effects_tick(&pool);
        assert(i == 14);
    }
    puts("PASS effects: timing of the drawings, end of a death, smoke gives way");
}

static void health_rules(void) {
    MmHealth h; MmBody b; int i;
    mm_body_init(&b, 0, 0, box);
    mm_health_init(&h);
    assert(h.energy == 99 && h.energy_max == 99);
    assert(mm_health_hit(&h, &b, 30, 1) == 1 && h.energy == 69);
    assert(b.vx > 0 && b.vy < 0 && !b.grounded);
    assert(mm_health_hit(&h, &b, 30, 1) == 0 && h.energy == 69);
    for (i = 0; i < MM_HIT_INVULNERABLE_TICKS - 1; ++i) mm_health_tick(&h);
    assert(mm_health_hit(&h, &b, 10, 0) == 0);
    mm_health_tick(&h);
    assert(h.stun == 0 && mm_health_hit(&h, &b, 10, 0) == 1 && b.vx < 0 && h.energy == 59);
    assert(mm_health_heal(&h, 1000) == 40 && h.energy == 99);
    mm_health_add_tank(&h);
    assert(h.energy_max == 199 && h.energy == 199);
    h.invulnerable = 0;
    assert(mm_health_hit(&h, &b, 500, 0) == 1 && h.dead && h.energy == 0);
    assert(mm_health_hit(&h, &b, 5, 0) == 0 && mm_health_heal(&h, 5) == 0);
}
/* Etapa 5.3: the knockback really moves the body. The hit sets vx/vy and the stun; the following
   ticks must keep that velocity even though mm_tick would otherwise recompute vx from the input
   and cancel the rise when jump is not held, and control returns only after the stun. */
static void knockback(void) {
    MmHealth h; MmBody b; int i, x0, y0;
    MmInput left = {.axis = -1}, right = {.axis = 1};
    reset(); floor_at(30);
    mm_samus_init(&b, 200, 192);
    mm_tick(&world, &b, idle);
    assert(b.grounded);
    mm_health_init(&h);
    x0 = b.x; y0 = b.y;
    assert(mm_health_hit(&h, &b, 5, 1) == 1);
    assert(b.vx == MM_HIT_KNOCK_VX && b.vy == MM_HIT_KNOCK_VY && !b.grounded);
    assert(b.stun == MM_HIT_STUN_TICKS && h.stun == MM_HIT_STUN_TICKS);
    assert(b.speed == 0 && b.run_extra == 0 && b.walking == 0);
    /* Hold the way back without jump: the throw still carries the body right and up. */
    for (i = 0; i < MM_HIT_STUN_TICKS; ++i) { mm_health_tick(&h); mm_tick(&world, &b, left); }
    assert(h.stun == 0 && b.stun == 0);
    assert(!b.grounded && b.vx == MM_HIT_KNOCK_VX && b.y < y0);
    assert(b.x - x0 >= 8 * MM_UNIT);
    /* Control is back, still in the air: steering accelerates from rest instead of the knock speed. */
    mm_tick(&world, &b, right);
    assert(b.vx == MM_AIR_ACCEL);
    /* A hit from the right throws left, as the mirror. */
    mm_samus_init(&b, 200, 192);
    mm_tick(&world, &b, idle);
    mm_health_init(&h);
    x0 = b.x; y0 = b.y;
    assert(mm_health_hit(&h, &b, 5, 0) == 1 && b.vx == -MM_HIT_KNOCK_VX);
    for (i = 0; i < MM_HIT_STUN_TICKS; ++i) mm_tick(&world, &b, right);
    assert(b.x < x0 - 8 * MM_UNIT && b.y < y0);
    puts("PASS knockback: the throw keeps its velocity through the stun and control returns after");
}
/* Etapa 5.1: the enemy core reuses the swept collision. A placeholder walker falls to the floor,
   walks into a wall, turns around and stops before a ledge. */
static void enemy_walker(void) {
    MmEnemyPool pool;
    MmEnemy *e;
    MmBody player;
    int i;
    reset(); floor_at(30);
    mm_samus_init(&player, 0, 0);
    for (i = 27; i < 30; ++i) tiles[i * 64 + 24] = 0;
    mm_enemy_pool_init(&pool);
    assert(mm_enemy_spawn(&pool, MM_ENEMY_WALKER, 40, 200, 0) == 0);
    e = &pool.enemies[0];
    assert(mm_enemy_rect(e).left == 40 && mm_enemy_rect(e).right == 56 &&
           mm_enemy_rect(e).top == 200 && mm_enemy_rect(e).bottom == 216);
    for (i = 0; i < 60; ++i) mm_enemy_tick(&world, &player, &pool, NULL);
    assert(e->grounded && mm_pixel(e->y) == 224 && e->age == 60);
    for (i = 0; i < 320; ++i) mm_enemy_tick(&world, &player, &pool, NULL);
    assert(e->grounded && mm_pixel(e->y) == 224 && e->facing_left && mm_pixel(e->x) < 176);
    /* A gap in the floor turns the walker before the front foot leaves the ground. */
    reset(); floor_at(30);
    for (i = 10; i <= 12; ++i) { tiles[30 * 64 + i] = 1; tiles[31 * 64 + i] = 1; }
    mm_enemy_pool_init(&pool);
    assert(mm_enemy_spawn(&pool, MM_ENEMY_WALKER, 48, 224, 0) == 0);
    e = &pool.enemies[0];
    for (i = 0; i < 40; ++i) mm_enemy_tick(&world, &player, &pool, NULL);
    assert(e->grounded && mm_pixel(e->y) == 224 && e->facing_left && mm_pixel(e->x) <= 64);
    /* The pool fills up and rejects unknown kinds without writing past the array. */
    reset(); floor_at(30);
    mm_enemy_pool_init(&pool);
    for (i = 0; i < MM_ENEMY_MAX; ++i)
        assert(mm_enemy_spawn(&pool, MM_ENEMY_WALKER, 8 + i * 24, 224, 0) == i);
    assert(mm_enemy_spawn(&pool, MM_ENEMY_WALKER, 8, 224, 0) == -1);
    assert(mm_enemy_spawn(&pool, MM_ENEMY_KIND_COUNT, 8, 224, 0) == -1);
    mm_enemy_tick(&world, &player, &pool, NULL);
    assert(pool.count == MM_ENEMY_MAX && pool.enemies[MM_ENEMY_MAX - 1].age == 1);
    puts("PASS enemy walker: falls, walks, turns at wall and ledge; full pool rejects spawns");
}
/* Etapa 5.2: the crawlers go all the way around. Inside a room: floor, wall, ceiling, wall, floor. Around
   a block: its top, both sides and its underside, without letting go. Halves of the original's radii. */
/* The box is free, and what is drawn has the surface right under (or over) its middle, also on a slope (B49). */
static int crawler_stands(const MmEnemy *e, int ceiling) {
    MmRect r = mm_enemy_rect(e), body = r;
    body.top -= e->sink; body.bottom -= e->sink;
    r.left = (r.left + r.right) / 2; r.right = r.left + 1;
    if (ceiling) r.bottom = r.top + 1; else r.top = r.bottom - 1;
    if (mm_rect_blocked(&world, body) || mm_rect_blocked(&world, r)) return 0;
    /* A pixel of slack: it is only pushed against the surface on the tick after it moves. */
    if (ceiling) r.top -= 2; else r.bottom += 2;
    return mm_rect_blocked(&world, r);
}
static void enemy_crawler(void) {
    static const int inside[4] = {MM_BACK_LEFT, MM_BACK_DOWN, MM_BACK_RIGHT, MM_BACK_UP};
    static const int outside[4] = {MM_BACK_RIGHT, MM_BACK_DOWN, MM_BACK_LEFT, MM_BACK_UP};
    MmEnemyPool pool;
    MmEnemy *e = &pool.enemies[0];
    MmBody player;
    int i, j, phase = 0, last = MM_BACK_UP;
    enemy_values(MM_ENEMY_ZOOMER, 15, 5, 16, 16);
    mm_samus_init(&player, 0, 0);
    reset(); floor_at(30);
    for (i = 0; i < 30; ++i) tiles[i * 64 + 24] = 0;
    mm_enemy_pool_init(&pool);
    assert(mm_enemy_spawn(&pool, MM_ENEMY_ZOOMER, 40, 224, MM_CRAWL_FLOOR_RIGHT) == 0);
    for (i = 0; i < 8; ++i) mm_enemy_tick(&world, &player, &pool, NULL);
    assert(e->x == 44 * MM_UNIT && mm_pixel(e->y) == 224); /* 0.5 px/tick */
    for (i = 0; i < 3000 && phase < 4; ++i) {
        mm_enemy_tick(&world, &player, &pool, NULL);
        assert(!mm_rect_blocked(&world, mm_enemy_rect(e)) && e->state == MM_ENEMY_STATE_IDLE);
        if (e->back != last) { assert(e->back == inside[phase]); last = e->back; ++phase; }
    }
    assert(phase == 4);
    /* A 4x4 tile block in the air. */
    reset();
    for (i = 12; i < 16; ++i) for (j = 20; j < 24; ++j) tiles[i * 64 + j] = 0;
    mm_enemy_pool_init(&pool);
    mm_enemy_spawn(&pool, MM_ENEMY_ZOOMER, 164, 80, MM_CRAWL_FLOOR_RIGHT);
    for (i = phase = 0, last = MM_BACK_UP; i < 2000 && phase < 8; ++i) {
        MmRect r;
        mm_enemy_tick(&world, &player, &pool, NULL);
        r = mm_enemy_rect(e);
        assert(!mm_rect_blocked(&world, r) && e->state == MM_ENEMY_STATE_IDLE);
        r.left -= 2; r.top -= 2; r.right += 2; r.bottom += 2;
        assert(mm_rect_blocked(&world, r)); /* Always on the block. */
        if (e->back != last) {
            /* Clockwise: the back points right on the block's right side. */
            assert(e->back == outside[phase & 3]); last = e->back; ++phase;
        }
    }
    assert(phase == 8);
    /* With nothing around it falls, faster and faster up to 4 px/tick, and crawls where it lands. */
    reset(); floor_at(30);
    mm_enemy_pool_init(&pool);
    mm_enemy_spawn(&pool, MM_ENEMY_ZOOMER, 100, 40, MM_CRAWL_FLOOR_RIGHT);
    for (i = 0; i < MM_CRAWL_TURNS; ++i) mm_enemy_tick(&world, &player, &pool, NULL);
    assert(e->state == MM_ENEMY_STATE_ATTACK);
    for (i = 0; i < 100; ++i) mm_enemy_tick(&world, &player, &pool, NULL);
    assert(e->state == MM_ENEMY_STATE_IDLE && e->back == MM_BACK_UP && mm_pixel(e->y) == 224);
    /* A ramp is a floor: it climbs without turning, at 3/4 of the speed. */
    reset(); floor_at(30);
    for (i = 0; i < 6; ++i) {
        tiles[(29 - i) * 64 + 20 + i] = 2;
        for (j = 21 + i; j < 64; ++j) tiles[(29 - i) * 64 + j] = 0;
    }
    mm_enemy_pool_init(&pool);
    mm_enemy_spawn(&pool, MM_ENEMY_ZOOMER, 100, 224, MM_CRAWL_FLOOR_RIGHT);
    for (i = 0; i < 600 && mm_pixel(e->x) < 240; ++i) {
        mm_enemy_tick(&world, &player, &pool, NULL);
        assert(e->back == MM_BACK_UP && crawler_stands(e, 0));
    }
    assert(mm_pixel(e->x) == 240 && mm_pixel(e->y) == 176);
    /* As fast to the right as to the left, up as down, on the floor as on the ceiling: 0.375 px a tick across. */
    for (j = 0; j < 8; ++j) {
        int left = j & 1, falls = j >> 1 & 1, ceiling = j >> 2, first = -1, x = 0, k;
        reset();
        for (i = 0; i < 64; ++i) {
            int c = i < 20 ? 0 : i > 39 ? 20 : i - 20, height = falls ? 26 - c : 6 + c, slope = i >= 20 && i < 40;
            for (k = 0; k < 32; ++k) {
                int row = ceiling ? k : 31 - k;
                if (k < height - (falls && slope)) tiles[row * 64 + i] = 0;
                else if (slope && k == height - falls) tiles[row * 64 + i] = ceiling ? 4 + falls : 2 + falls;
            }
        }
        mm_enemy_pool_init(&pool);
        k = (left != falls ? 26 : 6) * 8;
        mm_enemy_spawn(&pool, MM_ENEMY_ZOOMER, left ? 336 : 136, ceiling ? k : 256 - k - 16, MM_CRAWL_FLOOR_RIGHT);
        if (ceiling) { e->back = MM_BACK_DOWN; e->vy = -e->vy; }
        if (left) e->vx = -e->vx;
        for (i = 0; i < 3000; ++i) {
            mm_enemy_tick(&world, &player, &pool, NULL);
            x = mm_pixel(e->x);
            if (first < 0 && (left ? x <= 290 : x >= 180)) first = i;
            if (left ? x <= 180 : x >= 290) break;
        }
        assert(abs(i - first - 293) <= 4); /* 110 px */
    }
    /* So is a sloped ceiling, upside down: down along it to the right and back up to the left. */
    reset(); floor_at(31);
    for (i = 0; i < 64; ++i) for (j = 0; j < 20; ++j) {
        int edge = i < 20 ? 8 : i > 25 ? 14 : 8 + i - 20;
        if (j < edge) tiles[j * 64 + i] = 0; else if (j == edge && i >= 20 && i <= 25) tiles[j * 64 + i] = 4;
    }
    for (j = 0; j < 2; ++j) {
        mm_enemy_pool_init(&pool);
        mm_enemy_spawn(&pool, MM_ENEMY_ZOOMER, j ? 240 : 100, j ? 112 : 64, MM_CRAWL_FLOOR_RIGHT);
        e->back = MM_BACK_DOWN; e->vy = -e->vy; if (j) e->vx = -e->vx;
        for (i = 0; i < 900 && (j ? mm_pixel(e->x) > 100 : mm_pixel(e->x) < 240); ++i) {
            mm_enemy_tick(&world, &player, &pool, NULL);
            assert(e->back == MM_BACK_DOWN && crawler_stands(e, 1));
        }
        assert(mm_pixel(e->x) == (j ? 100 : 240) && mm_pixel(e->y) == (j ? 64 : 112));
    }
    /* The slopes and corners of the west shaft: it never takes a wall for a few ticks and comes back, nor jumps. */
    {
        static const short from[4][3] = {{1168, 56, 6}, {1047, 128, 7}, {288, 1072, 12}, {448, 624, 7}};
        MmWorld shaft = {&real_map_4[0][0], rows_160, 160, 162, 0, 0};
        for (j = 0; j < 4; ++j) {
            int before = -1, since = 0, x, y;
            mm_enemy_pool_init(&pool);
            mm_enemy_spawn(&pool, MM_ENEMY_ZOOMER, from[j][0], from[j][1], from[j][2]);
            last = e->back;
            for (i = 0; i < 6000; ++i) {
                x = mm_pixel(e->x); y = mm_pixel(e->y) + e->sink;
                mm_enemy_tick(&shaft, &player, &pool, NULL);
                assert(abs(mm_pixel(e->x) - x) <= 2 && abs(mm_pixel(e->y) + e->sink - y) <= 2);
                if (e->back == last) continue;
                assert(i < 60 || e->back != before || i - since > 8); /* Settled in from where it was put. */
                before = last; last = e->back; since = i;
            }
            assert(e->state == MM_ENEMY_STATE_IDLE);
        }
    }
    puts("PASS Zoomer: goes around rooms and blocks, climbs ramps and falls when nothing holds it");
}
/* Etapa 5.2: Skree hangs until Samus is within 48 px of its column, winds up, dives and burrows. */
static void enemy_skree(void) {
    MmEnemyPool pool;
    MmEnemy *e = &pool.enemies[0];
    MmBody player;
    int i, y;
    enemy_values(MM_ENEMY_SKREE, 15, 10, 16, 24);
    reset(); floor_at(30);
    mm_enemy_pool_init(&pool);
    assert(mm_enemy_spawn(&pool, MM_ENEMY_SKREE, 128, 64, 0) == 0); /* Center at x 136. */
    mm_samus_init(&player, 136 + MM_SKREE_SIGHT - 20, 160);
    for (i = 0; i < 60; ++i) mm_enemy_tick(&world, &player, &pool, NULL);
    assert(e->state == MM_ENEMY_STATE_IDLE && mm_pixel(e->y) == 64 && e->age == 60);
    player.x -= MM_UNIT;
    mm_enemy_tick(&world, &player, &pool, NULL);
    assert(e->state == MM_ENEMY_STATE_PREPARE);
    for (i = 0; i < MM_SKREE_PREPARE_TICKS; ++i) mm_enemy_tick(&world, &player, &pool, NULL);
    assert(e->state == MM_ENEMY_STATE_ATTACK && mm_pixel(e->y) == 64 && e->age == 0 && pool.events == MM_ENEMY_DIVED);
    mm_enemy_tick(&world, &player, &pool, NULL);
    assert(mm_pixel(e->x) == 129 && mm_pixel(e->y) == 70 && !pool.events);
    player.x = 0; /* She crossed: the dive steers back. */
    mm_enemy_tick(&world, &player, &pool, NULL);
    assert(mm_pixel(e->x) == 128 && mm_pixel(e->y) == 76);
    for (i = 0; i < 400 && e->state == MM_ENEMY_STATE_ATTACK; ++i) mm_enemy_tick(&world, &player, &pool, NULL);
    y = mm_pixel(e->y);
    assert(e->state == MM_ENEMY_STATE_BURROW && y + 24 <= 240 && y + 24 > 240 - MM_SKREE_DIVE_Y && pool.events == MM_ENEMY_BURROWED);
    for (i = 0; i < MM_SKREE_BURROW_TICKS; ++i) {
        assert(e->active && pool.flying == (i > MM_SKREE_BURROW_TICKS - MM_SKREE_CHIPS_AT ? 4 : i == MM_SKREE_BURROW_TICKS - MM_SKREE_CHIPS_AT ? 4 : 0));
        mm_enemy_tick(&world, &player, &pool, NULL);
    }
    { /* Its chips: two a side, up and then down through the floor, and gone out of the picture. */
        MmRect view = {0, 0, 256, 224};
        assert(pool.fireballs[0].vx == 320 && pool.fireballs[3].vx == -96 && pool.fireballs[0].kind == MM_THROWN_CHIP);
        for (i = 0; i < 60 && pool.flying; ++i) mm_enemy_tick(&world, &player, &pool, &view);
        assert(i > 5 && !pool.flying);
    }
    assert(!e->active && mm_pixel(e->y) == y + MM_SKREE_BURROW_TICKS - 1);
    puts("PASS Skree: hangs, winds up for 24 ticks, dives 6 px/tick steering toward Samus, burrows and throws four chips");
}
/* Etapa 5.2: Ripper flies at a fixed height and reverses at walls; it starts to the left. */
static void enemy_ripper(void) {
    MmEnemyPool pool;
    MmEnemy *e = &pool.enemies[0];
    MmBody player;
    int i;
    enemy_values(MM_ENEMY_RIPPER, 200, 5, 16, 8);
    reset();
    tiles[20 * 64 + 24] = 0;
    mm_samus_init(&player, 0, 0);
    mm_enemy_pool_init(&pool);
    assert(mm_enemy_spawn(&pool, MM_ENEMY_RIPPER, 40, 160, 0) == 0);
    for (i = 0; i < 40; ++i) mm_enemy_tick(&world, &player, &pool, NULL);
    assert(e->facing_left && mm_pixel(e->x) == 0 && mm_pixel(e->y) == 160);
    mm_enemy_tick(&world, &player, &pool, NULL);
    assert(!e->facing_left && mm_pixel(e->x) == 0);
    for (i = 0; i < 400 && !e->facing_left; ++i) mm_enemy_tick(&world, &player, &pool, NULL);
    assert(e->facing_left && mm_pixel(e->x) == 176 && mm_pixel(e->y) == 160);
    /* Off screen it stands still; with a pixel in view it flies. */
    {
        int x = e->x;
        MmRect far = {192, 0, 448, 224}, near = {191, 0, 447, 224};
        for (i = 0; i < 30; ++i) mm_enemy_tick(&world, &player, &pool, &far);
        assert(e->x == x);
        mm_enemy_tick(&world, &player, &pool, &near);
        assert(e->x != x);
    }
    puts("PASS Ripper: 200 HP, 5 damage, 16x8 body; flies at fixed height and turns at walls");
}
/* Etapa 5.2: Waver crosses the room at 1.5 px/tick on a wave of 128 ticks, spins near each end of the
   wave, turns at walls and bounces off floors. */
static void enemy_waver(void) {
    MmEnemyPool pool;
    MmEnemy *e = &pool.enemies[0];
    MmBody player;
    int i, top = 140, bottom = 140, spins = 0;
    enemy_values(MM_ENEMY_WAVER, 30, 10, 16, 16);
    mm_samus_init(&player, 0, 0);
    reset();
    mm_enemy_pool_init(&pool);
    assert(mm_enemy_spawn(&pool, MM_ENEMY_WAVER, 100, 140, 1) == 0 && !e->facing_left);
    for (i = 0; i < 128; ++i) {
        int y;
        mm_enemy_tick(&world, &player, &pool, NULL);
        y = mm_pixel(e->y);
        if (y < top) top = y;
        if (y > bottom) bottom = y;
        spins += e->timer == MM_WAVER_SPIN_TICKS;
    }
    assert(mm_pixel(e->x) == 292 && mm_pixel(e->y) == 140 && bottom == 140 && top == 15 && spins == 2 && !e->angle);
    for (i = 0; i < 200 && !e->facing_left; ++i) mm_enemy_tick(&world, &player, &pool, NULL);
    assert(e->facing_left && mm_pixel(e->x) == 496);
    reset(); floor_at(24); /* It meets the floor on its way down, and the wave turns over. */
    mm_enemy_pool_init(&pool);
    mm_enemy_spawn(&pool, MM_ENEMY_WAVER, 100, 175, 1);
    e->angle = 0xA8;
    mm_enemy_tick(&world, &player, &pool, NULL);
    assert(mm_pixel(e->y) == 176 && e->angle == 0x28);
    mm_enemy_tick(&world, &player, &pool, NULL);
    assert(mm_pixel(e->y) == 173);
    puts("PASS Waver: 1.5 px/tick on a wave, spins at its ends, turns at walls and bounces off floors");
}

/* Yapping Maw: throws its head at Samus up to 64 px away, holds her without damage, through open space only,
   and lets her go 65 ticks after it is back home. */
static void enemy_maw(void) {
    static MmEnemyPool pool;
    MmEnemy *e = &pool.enemies[0];
    MmBody player;
    int i, side, out, back, far, held;
    enemy_values(MM_ENEMY_MAW, 1600, 0, 32, 32);
    reset();
    mm_enemy_pool_init(&pool);
    assert(mm_enemy_spawn(&pool, MM_ENEMY_MAW, 200, 100, 0) == 0 && e->back == 4);
    mm_samus_init(&player, 0, 0);
    for (side = 0; side < 4; ++side) { /* Right, left, below and above; 60 px from center to center. */
        static const int at[4][3] = {{60, 0, 2}, {-60, 0, 6}, {0, 60, 4}, {0, -60, 0}};
        int cx = 216 + at[side][0] - (player.hitbox.left + player.hitbox.right) / 2;
        int cy = 116 + at[side][1] - (player.hitbox.top + player.hitbox.bottom) / 2;
        mm_enemy_pool_init(&pool);
        mm_enemy_spawn(&pool, MM_ENEMY_MAW, 200, 100, 0);
        player.x = cx * MM_UNIT; player.y = cy * MM_UNIT;
        for (i = out = back = far = held = 0; i < 400; ++i) {
            int dx, dy, d;
            mm_enemy_tick(&world, &player, &pool, NULL);
            if (mm_maw_hold(&world, &player, &pool)) ++held;
            else if (held) break;
            dx = mm_pixel(e->x) - 200; dy = mm_pixel(e->y) - 100;
            d = (dx < 0 ? -dx : dx) + (dy < 0 ? -dy : dy);
            if (d > far) { far = d; out = i; }
            assert(!!(pool.events & MM_ENEMY_BIT) == (e->age == MM_MAW_BITE_AGE) && e->age < MM_MAW_LOOP_TICKS);
            if (e->state == MM_MAW_ATTACK) { back = i; assert(e->back == at[side][2]); }
            if (held) { /* Her center stays in the pincers. */
                static const int grip[8][2] = {{0, -16}, {8, -8}, {16, 0}, {8, 8}, {0, 16}, {-8, 8}, {-16, 0}, {-8, -8}};
                assert(mm_pixel(player.x) + (player.hitbox.left + player.hitbox.right) / 2 == mm_pixel(e->x) + 16 + grip[e->back][0]);
                assert(mm_pixel(player.y) + (player.hitbox.top + player.hitbox.bottom) / 2 == mm_pixel(e->y) + 16 + grip[e->back][1]);
            }
        }
        printf("maw side %d: far %d at %d, back at %d, held %d until %d\n", side, far, out, back, held, i);
        assert(far >= 48 && far <= 68 && back > out && back < 100 && held > MM_MAW_COOL_TICKS && i < 400);
        assert(e->state == MM_MAW_WAIT && e->rest > 0 && abs(mm_pixel(e->x) - 200) <= 6 && abs(mm_pixel(e->y) - 100) <= 6);
        assert(!mm_maw_hold(&world, &player, &pool));
    }
    /* Too close or too far: it waits. */
    player.x = 210 * MM_UNIT; player.y = 90 * MM_UNIT;
    for (i = 0; i < 100; ++i) { mm_enemy_tick(&world, &player, &pool, NULL); assert(e->state == MM_MAW_WAIT && !mm_maw_hold(&world, &player, &pool)); }
    player.x = 360 * MM_UNIT;
    for (i = 0; i < 100; ++i) { mm_enemy_tick(&world, &player, &pool, NULL); assert(e->state == MM_MAW_WAIT); }
    /* Ice makes it let go, and so does its death. */
    for (side = 0; side < 2; ++side) {
        mm_enemy_pool_init(&pool);
        mm_enemy_spawn(&pool, MM_ENEMY_MAW, 200, 100, 0);
        player.x = 256 * MM_UNIT; player.y = 92 * MM_UNIT;
        for (i = held = 0; i < 200 && !held; ++i) { mm_enemy_tick(&world, &player, &pool, NULL); held = mm_maw_hold(&world, &player, &pool); }
        assert(held && mm_enemy_hurt(e, side ? 1600 : 1, !side) == side && !mm_maw_hold(&world, &player, &pool));
    }
    /* In the real room, from every place around each one, she never ends inside a wall. */
    {
        static const short homes[4][3] = {{0x408, 0x38, 0}, {0x2F8, 0xC8, 1}, {0x1F8, 0x38, 0}, {0x108, 0xC8, 1}};
        MmWorld room = {&real_map_3[0][0], rows_160, 160, 32, 0, 0};
        int k, dx, dy, tries = 0, caught = 0;
        for (k = 0; k < 4; ++k) for (dx = -100; dx <= 100; dx += 20) for (dy = -100; dy <= 100; dy += 20) {
            mm_samus_init(&player, homes[k][0] + dx - 8, homes[k][1] + dy - 24);
            if (mm_blocked(&room, &player, mm_pixel(player.x), mm_pixel(player.y))) continue;
            ++tries;
            mm_enemy_pool_init(&pool);
            mm_enemy_spawn(&pool, MM_ENEMY_MAW, homes[k][0] - 16, homes[k][1] - 16, homes[k][2]);
            for (i = held = 0; i < 200; ++i) {
                mm_enemy_tick(&room, &player, &pool, NULL);
                held |= mm_maw_hold(&room, &player, &pool);
                assert(!mm_blocked(&room, &player, mm_pixel(player.x), mm_pixel(player.y)));
            }
            caught += held;
        }
        printf("maw room: %d of %d places caught\n", caught, tries);
        assert(tries > 100 && caught > 20);
    }
    puts("PASS Yapping Maw: reaches 64 px, holds Samus without damage and lets her go; ice and death free her");
}

/* The first Alcoon of room 93AA: inside the pillar until Samus comes near, out through its top, a few
   steps, three fireballs, and back in when it gets too far from it. */
static void enemy_alcoon(void) {
    static const int climbs[3] = {0, -256, 256};
    static MmEnemyPool pool;
    MmWorld room = {&real_map_2[0][0], rows_64, 64, 32, 0, 0};
    MmEnemy *e = &pool.enemies[0];
    MmBody player;
    int i, top = 999, shots = 0, hidden = 0;
    enemy_values(MM_ENEMY_ALCOON, 200, 50, 16, 48);
    mm_samus_init(&player, 300, 112);
    mm_enemy_pool_init(&pool);
    assert(mm_enemy_spawn(&pool, MM_ENEMY_ALCOON, 128, 192, 0) == 0);
    for (i = 0; i < 100; ++i) mm_enemy_tick(&room, &player, &pool, NULL);
    assert(e->state == MM_ALCOON_WAIT && e->land_y == 112 && mm_pixel(e->y) == 192);
    mm_samus_init(&player, 136 + MM_ALCOON_SIGHT_X - 20, 112); /* 80 px from its center: not yet. */
    mm_enemy_tick(&room, &player, &pool, NULL);
    assert(e->state == MM_ALCOON_WAIT);
    player.x -= MM_UNIT;
    mm_enemy_tick(&room, &player, &pool, NULL);
    assert(e->state == MM_ALCOON_RISE && !e->facing_left);
    for (i = 0; e->state != MM_ALCOON_WALK; ++i) {
        assert(i < 100);
        mm_enemy_tick(&room, &player, &pool, NULL);
        if (mm_pixel(e->y) < top) top = mm_pixel(e->y);
    }
    assert(top == 192 - 150 && mm_pixel(e->y) == 112 && mm_pixel(e->x) == 128);
    for (i = 0; e->state != MM_ALCOON_SPIT; ++i) { assert(i < 60); mm_enemy_tick(&room, &player, &pool, NULL); }
    assert(i >= 30 && mm_pixel(e->x) == 128 + 8); /* Four steps of 2 px. */
    for (i = 1; i <= MM_ALCOON_SPIT_TICKS; ++i) {
        mm_enemy_tick(&room, &player, &pool, NULL);
        if (i % 48 == 0 && i <= 144) {
            int j, k = -1;
            for (j = 0; j < MM_FIREBALL_MAX; ++j) if (pool.fireballs[j].active && !pool.fireballs[j].age) k = j;
            assert(k >= 0 && pool.fireballs[k].vx == 1024 && pool.fireballs[k].vy == climbs[shots]);
            assert(mm_pixel(pool.fireballs[k].x) == mm_pixel(e->x) + 24 && mm_pixel(pool.fireballs[k].y) == mm_pixel(e->y) + 12);
            ++shots;
        }
    }
    assert(shots == 3 && e->state == MM_ALCOON_WALK && e->turns >= 1 && e->turns <= 3);
    for (i = 0; i < 400; ++i) { /* Every shot ends on a wall. */
        int j;
        mm_enemy_tick(&room, &player, &pool, NULL);
        for (j = 0; j < MM_FIREBALL_MAX; ++j)
            if (pool.fireballs[j].active) assert(!mm_rect_blocked(&room, mm_fireball_rect(&pool.fireballs[j])) && pool.fireballs[j].age < 250);
    }
    /* Samus stays behind it: it walks on, without spitting, until it is 112 px from home. */
    mm_samus_init(&player, 40, 112);
    for (i = 0; i < 4000 && !hidden; ++i) {
        mm_enemy_tick(&room, &player, &pool, NULL);
        hidden = e->state == MM_ALCOON_HIDE;
        assert(e->state != MM_ALCOON_WALK || !mm_rect_blocked(&room, mm_enemy_rect(e)));
    }
    if (hidden) {
        for (i = 0; i < 100 && e->state == MM_ALCOON_HIDE; ++i) mm_enemy_tick(&room, &player, &pool, NULL);
        assert(e->state == MM_ALCOON_WAIT && mm_pixel(e->x) == 128 && mm_pixel(e->y) == 192);
    }
    /* On an open floor it does get that far. */
    reset(); floor_at(20);
    mm_enemy_pool_init(&pool);
    mm_enemy_spawn(&pool, MM_ENEMY_ALCOON, 200, 170, 0);
    mm_samus_init(&player, 240, 118);
    for (i = 0; i < 100 && e->state != MM_ALCOON_WALK; ++i) mm_enemy_tick(&world, &player, &pool, NULL);
    assert(e->state == MM_ALCOON_WALK && mm_pixel(e->y) == 112);
    mm_samus_init(&player, 0, 0);
    for (i = 0; i < 1000 && e->state == MM_ALCOON_WALK; ++i) mm_enemy_tick(&world, &player, &pool, NULL);
    assert(e->state == MM_ALCOON_HIDE && mm_pixel(e->x) == 200 + MM_ALCOON_RANGE);
    for (i = 0; i < 100 && e->state == MM_ALCOON_HIDE; ++i) mm_enemy_tick(&world, &player, &pool, NULL);
    assert(e->state == MM_ALCOON_WAIT && mm_pixel(e->x) == 200 && mm_pixel(e->y) == 170);
    puts("PASS Alcoon: leaves the ground near Samus, walks, spits ahead, up and down, and goes back in");
}

static void equipment(void)
{
    MmProgress p; MmBody b; MmWeapon w;
    mm_progress_init(&p); mm_samus_init(&b, 0, 0); mm_weapon_init(&w);
    mm_progress_apply(&p, &b, &w);
    assert(!b.can_morph && !mm_owned(&p, MM_ITEM_BOMBS));
    p.abilities |= 1 << MM_ITEM_MORPH_BALL | 1 << MM_ITEM_CHARGE | 1 << MM_ITEM_ICE | 1 << MM_ITEM_HIGH_JUMP;
    mm_progress_apply(&p, &b, &w);
    assert(w.upgrades == (MM_BEAM_CHARGED | MM_BEAM_ICE) && b.jump_speed == MM_HIGH_JUMP && b.can_morph);
    w.charge = 60;
    mm_toggle(&p, MM_ITEM_CHARGE); mm_toggle(&p, MM_ITEM_HIGH_JUMP); mm_toggle(&p, MM_ITEM_MORPH_BALL);
    mm_toggle(&p, MM_ITEM_WAVE); /* Not hers. */
    mm_progress_apply(&p, &b, &w);
    assert(w.upgrades == MM_BEAM_ICE && !w.charge && b.jump_speed == MM_JUMP && !b.can_morph);
    assert(mm_owned(&p, MM_ITEM_CHARGE) && !mm_has(&p, MM_ITEM_CHARGE) && !mm_owned(&p, MM_ITEM_WAVE));
    p.abilities |= 1 << MM_ITEM_WAVE;
    assert(mm_has(&p, MM_ITEM_WAVE)); /* A new item comes turned on. */
    mm_toggle(&p, MM_ITEM_CHARGE);
    assert(mm_has(&p, MM_ITEM_CHARGE));
    puts("PASS equipment: what is turned off stops working and can be turned on again");
}

/* In and out of the ship: the ticks of each part, what the game is asked for and the hatch, that ends as it began. */
static void ship(void)
{
    MmShip s;
    int ticks = 0, opens = 0, shuts = 0, refills = 0, saves = 0, deepest = 0, last = 0, events;
    mm_ship_init(&s);
    assert(!mm_ship_tick(&s, 0) && !mm_ship_hatch(&s));
    mm_ship_board(&s);
    for (; s.state != MM_SHIP_IDLE; ++ticks) {
        int hatch;
        assert(ticks < 1000);
        events = mm_ship_tick(&s, refills == 10);
        opens += !!(events & MM_SHIP_EVENT_OPENS); shuts += !!(events & MM_SHIP_EVENT_SHUTS); refills += !!(events & MM_SHIP_EVENT_REFILL);
        if (events & MM_SHIP_EVENT_SAVE) { ++saves; assert(s.sink == MM_SHIP_DEPTH && refills == 10); }
        if (s.sink > deepest) deepest = s.sink;
        hatch = mm_ship_hatch(&s);
        assert(hatch - last <= 1 && last - hatch <= 2 && hatch >= 0 && hatch < MM_SHIP_HATCH_FRAMES);
        if (s.sink > 0 && s.sink < MM_SHIP_DEPTH) assert(hatch == MM_SHIP_HATCH_FRAMES - 1);
        last = hatch;
    }
    assert(ticks == 4 * MM_SHIP_HATCH_TICKS + 2 * 24 + 11 && opens == 2 && shuts == 2 && saves == 1 && deepest == MM_SHIP_DEPTH && !s.sink && !last);
    mm_ship_arrive(&s);
    assert(s.sink == MM_SHIP_DEPTH);
    for (ticks = saves = 0; s.state != MM_SHIP_IDLE; ++ticks) saves += !!(mm_ship_tick(&s, 1) & MM_SHIP_EVENT_SAVE);
    assert(ticks == 2 * MM_SHIP_HATCH_TICKS + 48 && saves == 1);
    puts("PASS ship: boards, refills, saves and leaves with the times of the original");
}

static void saves(void)
{
    static MmSave save, back;
    static unsigned char bytes[MM_SAVE_BYTES], empty[MM_SAVE_BYTES];
    unsigned sequence = 0;
    int i;
    save.progress.collected = 0x80000001UL; save.progress.abilities = 0x0FF8; save.progress.unequipped = 0x0110;
    save.energy_max = 1499; save.missiles_max = 230; save.supers_max = 50; save.station = MM_STATION_SHIP;
    save.energy = 1203; save.missiles = 7; save.supers = 1; save.seconds = 0x00012345UL; save.progress.doors = 0x8003;
    for (i = 0; i < MM_MAP_BYTES; ++i) save.explored[MM_MAP_CRATERIA][i] = (unsigned char)(i * 7);
    for (i = 0; i < 22 * MM_MAP_COLUMNS / 8; ++i) save.explored[MM_MAP_BRINSTAR][i] = (unsigned char)(i * 5 + 1);
    assert(MM_SAVE_BYTES <= 512); /* SAVE_COPY_SPACING */
    save.progress.abilities |= MM_CRATERIA_MAP;
    mm_save_pack(&save, 0xFFFF, bytes);
    assert(mm_save_unpack(bytes, &back, &sequence) && (back.progress.abilities & MM_CRATERIA_MAP));
    save.progress.abilities &= ~MM_CRATERIA_MAP;
    mm_save_pack(&save, 0xFFFF, bytes);
    assert(mm_save_unpack(bytes, &back, &sequence) && sequence == 0xFFFF);
    assert(back.progress.collected == save.progress.collected && back.progress.abilities == save.progress.abilities && back.progress.unequipped == 0x0110);
    assert(back.energy_max == 1499 && back.missiles_max == 230 && back.supers_max == 50 && back.station == MM_STATION_SHIP);
    assert(back.energy == 1203 && back.missiles == 7 && back.supers == 1 && back.seconds == 0x00012345UL && back.progress.doors == 0x8003);
    assert(!memcmp(back.explored, save.explored, sizeof save.explored));
    /* Any changed byte, an empty memory or an erased one is not a save, and leaves the target alone. */
    back.energy_max = 7;
    for (i = 0; i < MM_SAVE_BYTES; ++i) {
        bytes[i] ^= 0x10;
        assert(!mm_save_unpack(bytes, &back, &sequence));
        bytes[i] ^= 0x10;
    }
    { /* Saves of versions 1 to 4, as the older ROMs wrote them: the first had no word for what is turned off, and
         neither of those two had the energy, the ammo or the map of Brinstar. Only the fourth had the time, and none the doors. */
        static unsigned char old[MM_SAVE_BYTES];
        int version;
        for (version = 1; version <= 4; ++version) {
            unsigned char a = 0x5A, b = 0xA5;
            int size = version == 4 ? MM_SAVE_BYTES - 4 : version == 3 ? MM_SAVE_BYTES - 8 : 18 + 2 * version + MM_MAP_BYTES;
            memcpy(old, bytes, size);
            old[4] = (unsigned char)version;
            for (i = 0; i < size; ++i) { a = (unsigned char)(a + old[i]); b = (unsigned char)(b + a); }
            old[i] = a; old[i + 1] = b;
            back.energy = back.missiles = -1; back.explored[MM_MAP_BRINSTAR][0] = 9; back.seconds = 5; back.progress.doors = 9;
            assert(mm_save_unpack(old, &back, &sequence) && back.energy_max == 1499 && back.progress.abilities == 0x0FF8);
            assert(back.progress.unequipped == (version == 1 ? 0 : 0x0110) && back.energy == (version >= 3 ? 1203 : 1499) &&
                   back.missiles == (version >= 3 ? 7 : 230) && back.supers == (version >= 3 ? 1 : 50) && back.seconds == (version == 4 ? 0x00012345UL : 0) && !back.progress.doors);
            assert(!memcmp(back.explored[MM_MAP_CRATERIA], save.explored[MM_MAP_CRATERIA], MM_MAP_BYTES) && back.explored[MM_MAP_BRINSTAR][0] == (version >= 3));
        }
        old[4] = MM_SAVE_VERSION;
        assert(!mm_save_unpack(old, &back, &sequence));
        back.energy_max = 7;
    }
    assert(!mm_save_unpack(empty, &back, &sequence));
    memset(empty, 0xFF, sizeof empty);
    assert(!mm_save_unpack(empty, &back, &sequence) && back.energy_max == 7);
    assert(mm_save_newest((int[]){0, 0}, (unsigned[]){0, 0}) == -1);
    assert(mm_save_newest((int[]){1, 0}, (unsigned[]){1, 9}) == 0 && mm_save_newest((int[]){0, 1}, (unsigned[]){9, 1}) == 1);
    assert(mm_save_newest((int[]){1, 1}, (unsigned[]){4, 5}) == 1 && mm_save_newest((int[]){1, 1}, (unsigned[]){5, 4}) == 0);
    assert(mm_save_newest((int[]){1, 1}, (unsigned[]){0xFFFF, 0}) == 1);
    puts("PASS saves: round trip, damaged copies refused, newest copy found across the wrap");
}

/* Replays the buttons of a trace of the original on flat ground and follows Samus's centre tick by tick.
   Up to 1/64 px apart: an unmeasured fraction is left at the end of a slide. */
static void water_trace(const char *name, const WaterSample *trace, int count, int above_feet, int high_jump) {
    static unsigned char pool[256 * 64];
    MmWorld w = {pool, rows_256, 256, 64, 0, 0};
    MmBody b;
    int i, x, y, before = 0;
    for (i = 0; i < 256 * 64; ++i) pool[i] = i < 256 * 40;
    mm_samus_init(&b, 900, 320 - 48); b.can_morph = 1;
    if (high_jump) b.jump_speed = MM_HIGH_JUMP;
    for (i = 0; i < 8; ++i) mm_tick(&w, &b, idle);
    assert(b.grounded && !b.wet);
    w.water = (short)(320 - above_feet);
    x = b.x; y = b.y + (b.hitbox.top + b.hitbox.bottom) * 128;
    for (i = 0; i < count; ++i) {
        int held = trace[i].buttons, pressed = held & ~before, dx, dy;
        MmInput in = {0};
        before = held;
        in.axis = (short)((held >> 1 & 1) - (held & 1)); in.aim_y = (short)((held >> 3 & 1) - (held >> 2 & 1));
        in.up_pressed = pressed >> 2 & 1; in.down_pressed = pressed >> 3 & 1;
        in.jump_held = held >> 4 & 1; in.jump_pressed = pressed >> 4 & 1; in.run_held = held >> 5 & 1;
        mm_tick(&w, &b, in);
        dx = b.x - x; dy = b.y + (b.hitbox.top + b.hitbox.bottom) * 128 - y;
        /* The original records the tick she lands on before it puts her back on the floor. */
        if (abs(dx - trace[i].dx) > 4 || (abs(dy - trace[i].dy) > 4 && !b.grounded)) {
            fprintf(stderr, "%s, tick %d: %d %d, Super Metroid %d %d\n", name, i, dx, dy, trace[i].dx, trace[i].dy);
            assert(0);
        }
    }
}
#define WATER_TRACE(name, count, feet, high) water_trace(#name, reference_water_##name, count, feet, high)
#define WATER_COUNT(name) (int)(sizeof reference_water_##name / sizeof *reference_water_##name)
static void water(void) {
    MmWorld pool = {tiles, rows_64, 64, 32, 0, 0};
    MmBody b;
    MmHealth h;
    MmInput left_jump = {.axis = -1, .jump_pressed = 1, .jump_held = 1}, left = {.axis = -1, .jump_held = 1};
    int i, down;
    /* The first three meet a wall or a slope of the room they were measured in after these ticks. */
    WATER_TRACE(walk_right, 140, 300, 0); WATER_TRACE(run_left, 126, 300, 0); WATER_TRACE(walk_spin, 134, 300, 0);
    WATER_TRACE(walk_stop, WATER_COUNT(walk_stop), 300, 0); WATER_TRACE(walk_turn, WATER_COUNT(walk_turn), 300, 0);
    WATER_TRACE(jump_stand, WATER_COUNT(jump_stand), 300, 0); WATER_TRACE(jump_tap, WATER_COUNT(jump_tap), 300, 0);
    WATER_TRACE(jump_reverse, WATER_COUNT(jump_reverse), 300, 0);
    WATER_TRACE(spin_reverse, WATER_COUNT(spin_reverse), 300, 0);
    WATER_TRACE(crouch_morph, WATER_COUNT(crouch_morph), 300, 0);
    WATER_TRACE(high_jump, WATER_COUNT(high_jump), 300, 1);
    WATER_TRACE(surface_jump, WATER_COUNT(surface_jump), 28, 0); /* In and out of the water. */
    WATER_TRACE(surface_spin, WATER_COUNT(surface_spin), 28, 0);

    /* The kick off a wall barely rises: 0.25 px a tick (water_wall_open). */
    reset();
    for (i = 0; i < 32; ++i) tiles[i * 64 + 40] = 0;
    pool.water = 1;
    mm_samus_init(&b, 40 * 8 - 25, 100);
    b.grounded = 0; b.spin_jumping = 1; b.pose = MM_POSE_SPIN;
    mm_tick(&pool, &b, left_jump);
    assert(b.wet && b.submerged && b.pose == MM_POSE_WALL_KICK && b.vy == -MM_WATER_WALL_JUMP);
    for (i = 0; b.vy < 0; ++i) { mm_tick(&pool, &b, left); assert(b.pose == MM_POSE_WALL_KICK); }
    assert(i == 8);

    /* The Space Jump needs the head out of the water, and there it takes a slower fall. */
    b.can_space_jump = 1; b.vy = MM_SPACE_JUMP_MIN;
    mm_tick(&pool, &b, left_jump); assert(!b.space_jumped);
    pool.water = (short)(mm_pixel(b.y) + b.hitbox.bottom - 8); b.vy = MM_WATER_SPACE_JUMP_MIN;
    mm_tick(&pool, &b, left_jump); assert(b.wet && !b.submerged && b.space_jumped);
    pool.water = 0; b.vy = MM_WATER_SPACE_JUMP_MIN;
    mm_tick(&pool, &b, left_jump); assert(!b.wet && !b.space_jumped);

    /* Dry again above the surface, and a hit or a blast throws her less under it. */
    pool.water = 200;
    mm_samus_init(&b, 100, 40); mm_tick(&pool, &b, idle); assert(!b.wet && b.vy == MM_GRAVITY);
    mm_samus_init(&b, 100, 180); mm_tick(&pool, &b, idle); assert(b.wet && b.submerged == 0 && b.vy == MM_WATER_GRAVITY);
    mm_health_init(&h); mm_health_hit(&h, &b, 5, 0); assert(b.vy == -MM_WATER_KNOCKBACK);
    mm_body_bomb_jump(&b, 0); assert(b.vy == -MM_WATER_BOMB_JUMP);

    /* A ball rolls up to the walking speed. */
    reset(); floor_at(20); pool.water = 1;
    mm_samus_init(&b, 60, 160 - 48); b.can_morph = 1;
    for (i = 0; i < 8; ++i) mm_tick(&pool, &b, idle);
    for (down = 0; down < 2; ++down) {
        mm_tick(&pool, &b, (MmInput){.aim_y = 1, .down_pressed = 1});
        for (i = 0; i < 20; ++i) mm_tick(&pool, &b, idle);
    }
    assert(b.ball);
    for (i = 0; i < 127; ++i) mm_tick(&pool, &b, (MmInput){.axis = 1});
    assert(b.vx == MM_WATER_SNAP - MM_WATER_ACCEL);
    mm_tick(&pool, &b, (MmInput){.axis = 1}); assert(b.vx == MM_SPEED);
}

/* The room of the Bomb Torizo: floor at 208, walls at 32 and 240. */
static void torizo_room(void)
{
    int i, j;
    reset();
    for (i = 0; i < 32; ++i) for (j = 0; j < 32; ++j) tiles[i * 64 + j] = i >= 6 && i < 26 && j >= 4 && j < 30;
}

static int torizo_events(MmTorizo *t, MmEffects *e, int target, int missiles, int ticks)
{
    int i, all = 0;
    for (i = 0; i < ticks; ++i) { all |= mm_torizo_tick(t, &world, target, missiles, e); mm_effects_tick(e); }
    return all;
}

/* Awake and about to walk, with Samus on its left. */
static void torizo_ready(MmTorizo *t, MmEffects *e)
{
    int i;
    torizo_room();
    mm_effects_init(e);
    mm_torizo_init(t, 1);
    mm_torizo_wake(t);
    for (i = 0; i < 1000 && t->state != MM_TORIZO_FIGHTING; ++i) mm_torizo_tick(t, &world, 60, 5, e);
    assert(t->state == MM_TORIZO_FIGHTING);
}

static void torizo(void)
{
    static MmTorizo t; static MmEffects effects;
    MmRect body = {150, 120, 190, 200}, far_away = {40, 160, 56, 208};
    short x, y;
    int i, n, leaps, orbs, waves, claws, lowest, highest, before;

    /* Without the statue there is nothing. */
    torizo_room(); mm_effects_init(&effects);
    mm_torizo_init(&t, 0); mm_torizo_wake(&t);
    assert(t.state == MM_TORIZO_ABSENT && !torizo_events(&t, &effects, 60, 0, 10) && !mm_torizo_shown(&t));
    /* The statue waits for the bombs. */
    mm_torizo_init(&t, 1);
    assert(!torizo_events(&t, &effects, 60, 0, 500) && t.state == MM_TORIZO_STATUE && !mm_torizo_shown(&t));
    mm_torizo_wake(&t);
    torizo_events(&t, &effects, 60, 0, 119); assert(!mm_torizo_stone(&t, 0, &x, &y));
    mm_torizo_tick(&t, &world, 60, 0, &effects);
    assert(mm_torizo_stone(&t, 0, &x, &y) && x == 208 && y == 160 && !mm_torizo_stone(&t, 1, &x, &y));
    assert(!(torizo_events(&t, &effects, 60, 0, 123) & MM_TORIZO_STATUE_FALLS));
    assert(mm_torizo_stone(&t, 7, &x, &y) && x == 224 && y == 192);
    assert(mm_torizo_tick(&t, &world, 60, 0, &effects) == MM_TORIZO_STATUE_FALLS && mm_torizo_shown(&t));
    torizo_events(&t, &effects, 60, 0, 14); assert(mm_torizo_stone(&t, 0, &x, &y) && y > 160);
    torizo_events(&t, &effects, 60, 0, 100); for (i = 0; i < 8; ++i) assert(!mm_torizo_stone(&t, i, &x, &y));
    /* It cannot be hurt until it walks, on the floor and in its own colors. */
    assert(!mm_torizo_hurt(&t, 100) && !mm_torizo_touches(&t, &body) && t.fade == 0);
    torizo_ready(&t, &effects);
    assert(mm_pixel(t.x) == 179 && mm_pixel(t.y) == 160 && t.fade == MM_TORIZO_FADE_STEPS - 1 && t.health == 800);
    assert(t.patches == ((1 << MM_TORIZO_PATCH_EYE_1) | (1 << MM_TORIZO_PATCH_EYE_2) | (1 << MM_TORIZO_PATCH_EYE_3) | (1 << MM_TORIZO_PATCH_EYE_4)));
    assert(mm_torizo_touches(&t, &body) && !mm_torizo_touches(&t, &far_away));

    /* A turn of its walk is 5 + 0 + 5 + 19 + 16 + 7 + 0 + 7 + 17 + 18 px in 68 ticks. */
    for (i = 0; i < 40; ++i) mm_torizo_tick(&t, &world, 30, 5, &effects);
    torizo_ready(&t, &effects);
    before = mm_pixel(t.x);
    n = torizo_events(&t, &effects, 30, 5, 34); assert(n & MM_TORIZO_SOUND_THUD && before - mm_pixel(t.x) == 0 + 7 + 17 + 18 + 5);
    torizo_events(&t, &effects, 30, 5, 34); assert(before - mm_pixel(t.x) == 94);
    /* It never leaves the room, and turns at the wall. */
    for (i = 0; i < 400; ++i) { mm_torizo_tick(&t, &world, -90, 5, &effects); assert(mm_pixel(t.x) - 18 >= 32 && mm_pixel(t.y) == 160); }
    assert(t.list != MM_TORIZO_JUMP);
    /* Samus behind it: 72 ticks and it turns. */
    torizo_ready(&t, &effects);
    for (i = 0; t.facing_left; ++i) { assert(i < 140); mm_torizo_tick(&t, &world, 235, 5, &effects); }
    assert(i > 72);

    /* A claw when she is near, a leap back when she is nearer, and then what it throws. */
    torizo_ready(&t, &effects);
    leaps = orbs = waves = claws = 0; lowest = 0; highest = 999;
    for (i = 0; i < 6000; ++i) {
        int target = mm_pixel(t.x) + (t.facing_left ? -1 : 1) * (i / 100 & 1 ? 25 : 50);
        n = mm_torizo_tick(&t, &world, target, i < 3000 ? 0 : 5, &effects);
        mm_effects_tick(&effects);
        if (n & MM_TORIZO_SHAKES) ++leaps;
        for (before = 0; before < MM_TORIZO_SHOT_MAX; ++before) {
            int kind = t.shots[before].kind;
            orbs |= kind == MM_TORIZO_ORB; claws |= kind == MM_TORIZO_BLOW;
            if (kind == MM_TORIZO_CRESCENT) { assert(i >= 3000); waves = 1; }
        }
        if (mm_pixel(t.y) > lowest) lowest = mm_pixel(t.y);
        if (mm_pixel(t.y) < highest) highest = mm_pixel(t.y);
        assert(mm_pixel(t.x) - 18 >= 32 && mm_pixel(t.x) + 18 <= 240 && t.flying >= 0 && t.flying <= MM_TORIZO_SHOT_MAX);
    }
    assert(leaps > 5 && orbs && waves && claws && lowest == 160 && highest > 90 && highest < 130);

    /* Shots find the orbs only; a hit protects it for a while; its belly opens and its head goes. */
    torizo_ready(&t, &effects); t.patches = 0;
    t.shots[3] = (MmTorizoShot){MM_TORIZO_CRESCENT, 0, 0, 0, 100 * MM_UNIT, 100 * MM_UNIT}; t.flying = 1;
    assert(mm_torizo_shot_at(&t, &(MmRect){98, 85, 102, 90}, 0) == 3 && mm_torizo_shot_at(&t, &(MmRect){98, 85, 102, 90}, 1) == -1);
    t.shots[3].kind = MM_TORIZO_ORB;
    assert(mm_torizo_shot_at(&t, &(MmRect){98, 95, 102, 99}, 1) == 3 && mm_torizo_shot_at(&t, &(MmRect){98, 85, 102, 90}, 0) == -1);
    mm_torizo_shot_end(&t, 3); assert(!t.flying);
    assert(mm_torizo_hurt(&t, 100) && t.health == 700 && !mm_torizo_hurt(&t, 100));
    torizo_events(&t, &effects, 60, 5, 11); assert(!mm_torizo_hurt(&t, 100));
    torizo_events(&t, &effects, 60, 5, 1); assert(mm_torizo_hurt(&t, 351) && t.health == 349 && !t.belly);
    torizo_events(&t, &effects, 60, 5, 60); assert(t.belly && !t.headless && t.patches == 1 << MM_TORIZO_PATCH_BELLY);
    t.patches = 0; assert(mm_torizo_hurt(&t, 250));
    torizo_events(&t, &effects, 60, 5, 60); assert(t.headless && t.patches == 1 << MM_TORIZO_PATCH_HEAD);
    for (i = 0; i < 3000; ++i) {
        mm_torizo_tick(&t, &world, 130, 5, &effects);
        assert(mm_pixel(t.x) - 18 >= 32 && mm_pixel(t.x) + 18 <= 240 && t.list != MM_TORIZO_WALK_A && t.list != MM_TORIZO_WALK_B);
    }
    /* The end: explosions, and then the prizes. */
    assert(mm_torizo_hurt(&t, 100) && !t.health && t.state == MM_TORIZO_EXPLODING && !mm_torizo_hurt(&t, 100) && !mm_torizo_touches(&t, &body));
    for (i = n = before = 0; t.state != MM_TORIZO_BEATEN || t.prizes; ++i) {
        int events = torizo_events(&t, &effects, 130, 5, 1);
        assert(i < 500);
        if (events & MM_TORIZO_WON) ++before;
        if (events & MM_TORIZO_PRIZE) { ++n; assert(before == 1 && t.prize_x >= 64 && t.prize_x < 192 && t.prize_y >= 96 && t.prize_y < 160); }
    }
    assert(n == MM_TORIZO_PRIZES && before == 1 && !mm_torizo_shown(&t));
    assert(!torizo_events(&t, &effects, 130, 5, 10) && t.dripping >= 0);
    t.prizes = 1; assert(torizo_events(&t, &effects, 130, 5, 1) == MM_TORIZO_PRIZE); /* One the game had no place for. */
    /* Its belly drips once it is open: down to the floor, a splash of 24 ticks and gone. */
    torizo_ready(&t, &effects); assert(!t.dripping);
    mm_torizo_hurt(&t, 451);
    for (i = 0; !t.belly || t.hold; ++i) { assert(i < 100 && !t.dripping); mm_torizo_tick(&t, &world, 60, 5, &effects); }
    assert(t.dripping >= 6 && t.drips[0].vx < 0 && t.drips[0].vy < 0 && mm_torizo_drip_look(&t.drips[0]) == 0);
    for (i = 0; !t.drips[0].splash; ++i) { assert(i < 120); mm_torizo_tick(&t, &world, 60, 5, &effects); }
    assert(mm_pixel(t.drips[0].y) == 205 && mm_torizo_drip_look(&t.drips[0]) == 1);
    for (i = 0; i < 23; ++i) mm_torizo_tick(&t, &world, 60, 5, &effects);
    assert(mm_torizo_drip_look(&t.drips[0]) == 3);
    for (i = n = 0; i < 1600; ++i) {
        int others = t.dripping;
        mm_torizo_tick(&t, &world, 60, 5, &effects);
        if (t.dripping > others) ++n;
        assert(t.dripping >= 0 && t.dripping <= MM_TORIZO_DRIP_MAX);
    }
    assert(n > 40 && n < 160);
    /* The dust of a landing. */
    mm_effects_init(&effects);
    mm_effect_add(&effects, MM_EFFECT_DUST, 50, 100, 0);
    for (i = 0; i < 15; ++i) mm_effects_tick(&effects);
    assert(mm_effect_frame(&effects.effects[0]) == 3);
    mm_effects_tick(&effects); assert(!effects.live);
}

/* The faces and the eye of Brinstar, with the times of the original's lists. */
static void watchers(void) {
    MmGlow glow;
    MmFace face = {100, 100, -1, 0};
    MmEye eye;
    int i, green, red;
    static const int steps[] = {0, 1, 2, 3, 3, 2, 1, 0, 0};
    mm_glow_init(&glow);
    for (i = 1; i < 16; ++i) { mm_glow_tick(&glow); assert(glow.step == -1); }
    for (i = 0; i < 9 * 16; ++i) { mm_glow_tick(&glow); assert(glow.step == steps[i / 16]); }
    /* It turns only to its side, near her on both axes, and once. */
    assert(!mm_face_tick(&face, 130, 100) && !mm_face_tick(&face, 36, 100) && !mm_face_tick(&face, 90, 164) && !face.ticks);
    assert(mm_face_tick(&face, 37, 163));
    for (i = 1; i <= 48; ++i) { assert(mm_face_drawing(&face) == 0); assert(!mm_face_tick(&face, 200, 100)); }
    for (i = 0; i < 16; ++i) { assert(mm_face_drawing(&face) == 1); mm_face_tick(&face, 200, 100); }
    for (i = 0; i < 40000; ++i) { assert(mm_face_drawing(&face) == 2); mm_face_tick(&face, 200, 100); }
    face.ticks = 0; face.side = 1;
    assert(!mm_face_tick(&face, 90, 100) && mm_face_tick(&face, 130, 100));
    /* Directions: exact on the axes and diagonals, and always growing around the turn. */
    assert(mm_angle(0, -9) == 0 && mm_angle(9, -9) == 32 && mm_angle(9, 0) == 64 && mm_angle(9, 9) == 96);
    assert(mm_angle(0, 9) == 128 && mm_angle(-9, 9) == 160 && mm_angle(-9, 0) == 192 && mm_angle(-9, -9) == 224 && mm_angle(0, 0) == 0);
    for (i = 1, red = 0; i <= 128; ++i) { int a = mm_angle(i, -128); assert(a >= red && a <= 32); red = a; }
    /* The eye: awake 32 ticks after it finds her, 128 px away; it loses her at 176. */
    mm_eye_init(&eye, 1000, 500);
    assert(mm_eye_drawing(&eye) == MM_EYE_CLOSED && !mm_eye_light(&eye, &green) && !green);
    mm_eye_tick(&eye, 1128, 500); assert(eye.state == MM_EYE_WAITING);
    mm_eye_tick(&eye, 1127, 500); assert(eye.state == MM_EYE_WAKING);
    for (i = 1; i < 32; ++i) { assert(!mm_eye_tick(&eye, 1100, 600)); assert(mm_eye_drawing(&eye) == MM_EYE_CLOSED); }
    assert(mm_eye_tick(&eye, 1100, 600) == 1 && eye.state == MM_EYE_ACTIVE && mm_eye_drawing(&eye) == 6);
    assert(mm_eye_light(&eye, &green) == 1 && green == 1);
    for (i = 0; i < 6; ++i) mm_eye_tick(&eye, 1175, 500);
    assert(mm_eye_light(&eye, &green) == 4 && green == 4 && mm_eye_drawing(&eye) == 4);
    for (i = 0; i < 8; ++i) mm_eye_tick(&eye, 1175, 500);
    assert(mm_eye_light(&eye, &green) == 4 && green == 2);
    for (i = 0; i < 8; ++i) mm_eye_tick(&eye, 1175, 500);
    assert(mm_eye_light(&eye, &green) == 4 && green == 4);
    assert(mm_eye_tick(&eye, 1176, 500) == -1 && mm_eye_light(&eye, &green) == 4);
    for (i = 0; i < 16; ++i) { assert(mm_eye_light(&eye, &green) == (18 - i) / 4); mm_eye_tick(&eye, 1300, 500); }
    assert(!mm_eye_light(&eye, &green));
    for (i = 16; i < 32; ++i) { assert(eye.state == MM_EYE_LOSING && mm_eye_drawing(&eye) == 4); mm_eye_tick(&eye, 1300, 500); }
    assert(eye.state == MM_EYE_WAITING && mm_eye_drawing(&eye) == 4); /* Its lids are slower. */
    for (i = 32; i < 56; ++i) mm_eye_tick(&eye, 1300, 500);
    assert(mm_eye_drawing(&eye) == MM_EYE_HALF);
    for (i = 56; i < 61; ++i) mm_eye_tick(&eye, 1300, 500);
    assert(mm_eye_drawing(&eye) == MM_EYE_CLOSED);
}

int main(void) {
    int i;
    PLAIN(rows_16, 16); PLAIN(rows_64, 64); PLAIN(rows_160, 160); PLAIN(rows_256, 256); PLAIN(rows_288, 288);
    diagonal_controls();
    samus_jump_measure();
    samus_slope_sweep(); ramps_as_original();
    samus_hitboxes(); samus_tunnels();
    measured_postures();
    turn_animation();
    normal_jump_animation();
    slope_spin_takeoff();
    beam_impacts();
    measured_beams();
    measured_missiles();
    missile_loadout();
    movement(); air_steering(); collisions(); jump_and_ledge(); states(); physics(); variable_jump(); ledge_jump();
    slopes(); ceilings(); ceilings_real(); slope_sweep(); tunnels(); wall_climb(); wall_jump_rules(); wall_jump_animation(); moonwalk(); poses(); crouch_poses(); crouch_tap(); double_tap(); ball_poses(); aiming(); beam_from_muzzle(); cannon_trace_matches_formula(); beam_flight_matches_pixel_walk(); morph_rules(); ball_stands_on_slope();
    ball_stand_real(); camera_and_input(); doors(); world_map(); door_locks(); hud_cells(); minimap(); health_rules(); knockback(); items(); saves(); equipment(); beam_upgrades(); space_jump(); bombs(); water(); blocks(); drops(); effects(); enemy_walker(); enemy_crawler(); enemy_skree(); enemy_ripper(); enemy_waver(); enemy_alcoon(); enemy_maw(); enemy_shaft(); torizo(); watchers(); ship(); real_levels();
    puts("All core regression tests passed."); return 0;
}
