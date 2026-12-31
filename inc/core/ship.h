#ifndef MM_SHIP_H
#define MM_SHIP_H
/* Portable C: Samus in and out of her ship, with the times of the original (functions $A2:A942 to $A2:ABA5). */
enum { MM_SHIP_IDLE, MM_SHIP_OPENING, MM_SHIP_LOWERING, MM_SHIP_SHUTTING, MM_SHIP_INSIDE,
       MM_SHIP_OPENING_OUT, MM_SHIP_RAISING, MM_SHIP_SHUTTING_OUT };
#define MM_SHIP_HATCH_TICKS 144 /* Of the hatch to open, or to shut. */
#define MM_SHIP_DEPTH 48 /* Pixels she goes down. */
#define MM_SHIP_SPEED 2 /* Pixels a tick; half of it on the first way out. */
#define MM_SHIP_REFILL 2 /* Of energy and of each ammo, a tick. */
#define MM_SHIP_HATCH_FRAMES 10 /* Drawings of the hatch; 0 is shut. */
/* What the game does in a tick. */
enum { MM_SHIP_EVENT_OPENS = 1, MM_SHIP_EVENT_SHUTS = 2, MM_SHIP_EVENT_REFILL = 4, MM_SHIP_EVENT_SAVE = 8 };

typedef struct {
    short state, ticks; /* Ticks into the state. */
    short sink; /* Pixels she is down. */
    short arriving; /* A new game: she comes out slowly, and the game is saved at the end. */
} MmShip;

void mm_ship_init(MmShip *ship);
void mm_ship_board(MmShip *ship);
void mm_ship_arrive(MmShip *ship); /* She starts inside. */
int mm_ship_tick(MmShip *ship, int full); /* full: nothing left to refill. Returns MM_SHIP_EVENT_*. */
int mm_ship_hatch(const MmShip *ship);
#endif
