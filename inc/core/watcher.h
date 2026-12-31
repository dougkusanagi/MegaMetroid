#ifndef MM_WATCHER_H
#define MM_WATCHER_H
/* Portable C: the stone faces and the eye of Brinstar, that notice Samus once she has the Morph Ball. Numbers and
   times are the ones of the original (objects EA7F and E6BF, bank A8). */

#define MM_FACE_REACH 64 /* On each axis, between centres. */
#define MM_FACE_TURN_TICKS 48 /* Before it moves. */
#define MM_FACE_HALF_TICKS 16
#define MM_GLOW_TICKS 16 /* Of each step. */
#define MM_EYE_WAKE_REACH 128
#define MM_EYE_FOLLOW_REACH 176 /* Sideways; up and down it loses her where it found her. */
#define MM_EYE_WAKE_TICKS 32
#define MM_EYE_LIGHT_TICKS 6 /* The light opens. */
#define MM_EYE_DIM_TICKS 16 /* And it goes out. */
#define MM_EYE_CLOSED 16 /* Drawings, after the 16 directions. */
#define MM_EYE_HALF 17

/* All faces glow together: steps 0 to 3 and back. */
typedef struct { short ticks, next, step; } MmGlow; /* step: -1 before the first. */
void mm_glow_init(MmGlow *glow);
void mm_glow_tick(MmGlow *glow);

/* side: the only one it turns to, -1 or 1. It turns once, until she leaves the room. */
typedef struct { short x, y, side, ticks; } MmFace;
int mm_face_tick(MmFace *face, int x, int y);
int mm_face_drawing(const MmFace *face); /* 0 ahead, 1 half way, 2 to its side. */

enum { MM_EYE_WAITING, MM_EYE_WAKING, MM_EYE_ACTIVE, MM_EYE_LOSING };
typedef struct {
    short x, y, state, ticks;
    short closing; /* Ticks into the drawings of losing her; they outlast that state. -1: closed. */
    short light, dimming; /* Ticks of light, and how many it has left once it goes out. */
    unsigned char angle; /* Of Samus from it: 0 up, clockwise, 256 a turn. */
} MmEye;
void mm_eye_init(MmEye *eye, int x, int y);
/* Returns 1 when its ray starts, -1 when it stops and 0 otherwise. */
int mm_eye_tick(MmEye *eye, int x, int y);
int mm_eye_drawing(const MmEye *eye);
/* Red and green its light adds to the picture, 0 to 4 levels of the VDP; both 0 without light. */
int mm_eye_light(const MmEye *eye, int *green);
/* Direction of a vector, y down: 0 up, clockwise, 256 a turn. */
int mm_angle(int dx, int dy);
#endif
