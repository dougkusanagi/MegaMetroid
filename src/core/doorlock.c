#include "core/doorlock.h"

void mm_lock_init(MmDoorLock *lock, int open)
{
    lock->state = open ? MM_DOOR_OPEN : MM_DOOR_CLOSED;
    lock->ticks = lock->hits = lock->flash = 0;
}

int mm_lock_hit(MmDoorLock *lock, int color, int shot)
{
    int needed;
    if (lock->state != MM_DOOR_CLOSED) return 0;
    switch (color) {
    case MM_LOCK_BLUE: needed = 1; break;
    case MM_LOCK_RED: needed = shot == MM_SHOT_SUPER ? 1 : shot == MM_SHOT_MISSILE ? MM_RED_DOOR_HITS : 0; break;
    default: needed = shot == MM_SHOT_SUPER ? 1 : 0; break;
    }
    if (!needed) return 0;
    /* A super opens a red door at once; missiles are counted. */
    if (needed == 1 || ++lock->hits >= needed) {
        lock->state = MM_DOOR_OPENING;
        lock->ticks = lock->flash = 0;
        return 1;
    }
    lock->flash = MM_DOOR_FLASH_TICKS;
    return 0;
}

void mm_lock_tick(MmDoorLock *lock)
{
    if (lock->flash) --lock->flash;
    if (lock->state == MM_DOOR_CLOSING) {
        if (++lock->ticks >= MM_DOOR_OPEN_TICKS) mm_lock_init(lock, 0);
        return;
    }
    if (lock->state != MM_DOOR_OPENING) return;
    if (++lock->ticks >= MM_DOOR_OPEN_TICKS) lock->state = MM_DOOR_OPEN;
}

int mm_lock_flashes(const MmDoorLock *lock) { return lock->flash && (lock->flash - 1) % 7 >= 4; }

int mm_lock_solid(const MmDoorLock *lock) { return lock->state != MM_DOOR_OPEN; }

int mm_lock_frame(const MmDoorLock *lock)
{
    if (lock->state == MM_DOOR_OPEN) return MM_DOOR_FRAMES;
    if (lock->state == MM_DOOR_CLOSING) return MM_DOOR_STEPS - lock->ticks / MM_DOOR_STEP_TICKS;
    return lock->state == MM_DOOR_CLOSED ? 0 : 1 + lock->ticks / MM_DOOR_STEP_TICKS;
}

int mm_lock_at(const MmDoorLock *locks, const MmRect *caps, int count, int x, int y)
{
    int i;
    for (i = 0; i < count; ++i) {
        const MmRect *cap = &caps[i];
        if (mm_lock_solid(&locks[i]) && x >= cap->left && x < cap->right &&
            y >= cap->top && y < cap->bottom) return i;
    }
    return -1;
}

int mm_lock_shot(const MmDoorLock *locks, const MmRect *caps, int count, MmRect shot)
{
    int i;
    for (i = 0; i < count; ++i) {
        const MmRect *cap = &caps[i];
        if (mm_lock_solid(&locks[i]) && shot.left < cap->right && shot.right > cap->left &&
            shot.top < cap->bottom && shot.bottom > cap->top) return i;
    }
    return -1;
}
