#include "water.h"

#define SCREEN_LINES 224
#define HINT_LEAD 2 /* The interrupt comes this many lines before the surface: the colors take two blanks. */
#define MODE1 0x8004 /* Register 0, as SGDK sets it; HINT is the horizontal interrupt. */
#define HINT 0x10
#define CRAM_START 0xC0000000

/* What the interrupts write; both read whole longs. */
static u16 dry_shown[16] __attribute__((aligned(4))), wet_shown[16] __attribute__((aligned(4)));
static vs16 surface;
static bool open, active;
static vbool tinted; /* The surface of this frame has passed. */

static void show(const u16 *colors)
{
    vu32 *data = (vu32 *)VDP_DATA_PORT;
    const u32 *from = (const u32 *)colors;
    *data = from[0]; *data = from[1]; *data = from[2]; *data = from[3];
}

/* Eight colors from the start of a horizontal blank, already in registers. The VDP takes some 16 words a line while
   it draws, so the last ones reach it with the next line a third of the way: the change is spread over two lines. */
static inline __attribute__((always_inline)) void show_in_blank(const u16 *colors)
{
    vu32 *data = (vu32 *)VDP_DATA_PORT;
    const u32 *from = (const u32 *)colors;
    u32 a = from[0], b = from[1], c = from[2], d = from[3];
    while (GET_VDP_STATUS(VDP_HBLANK_FLAG)) ;
    while (!GET_VDP_STATUS(VDP_HBLANK_FLAG)) ;
    *data = a; *data = b; *data = c; *data = d;
}

static HINTERRUPT_CALLBACK at_surface(void)
{
    /* The counter starts over after each interrupt. It stays on: the VDP would keep the ones that came while it
       was off and give them all at the start of the next frame. One held back into the blank is of no use either. */
    if (tinted || GET_VDP_STATUS(VDP_VBLANK_FLAG)) return;
    tinted = TRUE;
    *(vu16 *)VDP_CTRL_PORT = 0x8F02;
    *(vu32 *)VDP_CTRL_PORT = CRAM_START;
    show_in_blank(wet_shown);
    show_in_blank(&wet_shown[8]);
}

static void at_blank(void)
{
    vu16 *control = (vu16 *)VDP_CTRL_PORT;
    s16 line = surface;
    *control = 0x8F02;
    *(vu32 *)VDP_CTRL_PORT = CRAM_START;
    show(dry_shown);
    show(&dry_shown[8]);
    *control = 0x8A00 | (line < SCREEN_LINES ? line - HINT_LEAD : 0xFF);
    tinted = FALSE;
}

/* A level of green and two of blue: what the water adds, (0, 24, 57) in the original, at the levels of the VDP. */
static u16 tint(u16 color)
{
    u16 green = color & 0x0E0, blue = color & 0xE00;
    return (color & 0x00E) | (green < 0x0E0 ? green + 0x020 : green) | (blue < 0xA00 ? blue + 0x400 : 0xE00);
}

static void set_active(bool on)
{
    SYS_disableInts();
    active = on;
    SYS_setHIntCallback(on ? at_surface : NULL);
    SYS_setVIntCallback(on ? at_blank : NULL);
    *(vu16 *)VDP_CTRL_PORT = on ? MODE1 | HINT : MODE1;
    SYS_enableInts();
}

void water_open(const u16 *dry, bool black)
{
    u16 i;
    for (i = 0; i < 16; ++i) {
        dry_shown[i] = black ? 0 : dry[i];
        wet_shown[i] = black ? 0 : tint(dry[i]);
    }
    surface = SCREEN_LINES;
    open = TRUE;
    set_active(TRUE);
}

void water_close(void)
{
    if (!open) return;
    open = FALSE;
    set_active(FALSE);
}

void water_hold(bool held)
{
    if (!open) return;
    if (!held) { memset(dry_shown, 0, sizeof dry_shown); memset(wet_shown, 0, sizeof wet_shown); }
    set_active(!held);
}

void water_line(s16 line) { surface = line; }

void water_dry(u16 *colors)
{
    if (active) memcpy(colors, dry_shown, sizeof dry_shown);
}

/* part: 0 to 256. The levels are the even numbers up to 14, and the products stay in 16 bits. */
static u16 blend(u16 from, u16 to, u16 part)
{
    u16 shift, out = 0;
    if (from == to) return to;
    for (shift = 0; shift < 12; shift += 4) {
        s16 a = from >> shift & 0xE, b = to >> shift & 0xE;
        out |= ((u16)(a + (muls(b - a, part) >> 8)) & 0xE) << shift;
    }
    return out;
}

/* PAL0 as it is seen above and below the surface, and the other three palettes. */
static void fade(const u16 *to, const u16 *to_wet, u16 frames)
{
    static u16 from[64], now[48], from_wet[16]; /* Too large for the stack. */
    u16 frame, i;
    PAL_getColors(0, from, 64);
    memcpy(from, dry_shown, sizeof dry_shown);
    memcpy(from_wet, wet_shown, sizeof wet_shown);
    for (frame = 1; frame <= frames; ++frame) {
        u16 part = divu((u32)frame << 8, frames);
        for (i = 0; i < 48; ++i) now[i] = blend(from[16 + i], to[16 + i], part);
        PAL_setColors(16, now, 48, DMA_QUEUE);
        for (i = 0; i < 16; ++i) {
            dry_shown[i] = blend(from[i], to[i], part);
            wet_shown[i] = blend(from_wet[i], to_wet[i], part);
        }
        SYS_doVBlankProcess();
    }
}

void fade_in(const u16 *colors, u16 frames)
{
    u16 wet[16], i;
    if (!active) { PAL_fadeInAll(colors, frames, FALSE); return; }
    for (i = 0; i < 16; ++i) wet[i] = tint(colors[i]);
    fade(colors, wet, frames);
}

void fade_out(u16 frames)
{
    if (active) fade(palette_black, palette_black, frames);
    else PAL_fadeOutAll(frames, FALSE);
}

void fade_to(const u16 *colors, u16 frames)
{
    if (active) fade(colors, colors, frames);
    else PAL_fadeToAll(colors, frames, FALSE);
}
