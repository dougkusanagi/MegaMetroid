#include "core/world.h"
/* Room 948C: scroll PLMs at blocks (23..24,15) and (22..25,12).
   Keep the last setting between them, including when the player reverses. */
int mm_shaft_open(int open, int x, int feet)
{
    if (feet > 256) return 1; /* Also covers entry through the lower door. */
    if (feet > 240 && x >= 368 && x < 400) return 1;
    /* A direct spawn in either side of the upper corridor bypasses the trigger. */
    if (feet <= 208 && ((x >= 352 && x < 416) || x < 256 || x >= 512)) return 0;
    return open;
}

static int clamp(int v, int low, int high)
{
    if (high < low) high = low;
    return v < low ? low : v > high ? high : v;
}
MmCamera mm_camera(int x, int y, int width, int height, MmRect bounds)
{
    MmCamera c;
    c.x = clamp(x - width / 2, bounds.left, bounds.right - width);
    c.y = clamp(y - height / 2, bounds.top, bounds.bottom - height);
    return c;
}
/* Entering a zone with other limits, the view slides to its place instead of jumping. */
MmCamera mm_camera_ease(MmCamera from, MmCamera to)
{
    int moved = to.x - from.x;
    if (moved > MM_CAMERA_STEP && moved <= MM_CAMERA_SLIDE) to.x = from.x + MM_CAMERA_STEP;
    else if (moved < -MM_CAMERA_STEP && moved >= -MM_CAMERA_SLIDE) to.x = from.x - MM_CAMERA_STEP;
    return to;
}
MmRect mm_camera_bounds(int x, int y, MmRect fallback, const MmCameraZone *zones, int count)
{
    int i;
    for (i = 0; i < count; ++i) {
        MmRect r = zones[i].trigger;
        if (x >= r.left && x < r.right && y >= r.top && y < r.bottom) return zones[i].bounds;
    }
    return fallback;
}
