#include "death.h"
#include "title.h"
#include "water.h"
#include "resources.h"

#define DARKEN_FRAMES 8
#define ALONE_FRAMES 22 /* Still in the pose she died in. */
#define FLASH_AT 16
#define FLASH_FRAMES 60
#define YELLOW_CYCLE 4 /* One frame of yellow in every four. */
#define STEPS 9
#define PIECES_FRAMES 5
#define FADE_FRAMES 32
#define BODY_WIDTH 24
#define BODY_FEET 50 /* The drawing is empty below them. */
#define PIECES_MARGIN_X 24 /* The pieces' cell around the body. */
#define PIECES_MARGIN_Y 14
#define WHITE RGB3_3_3_TO_VDPCOLOR(7, 7, 7)
#define YELLOW RGB3_3_3_TO_VDPCOLOR(7, 7, 0)

/* Frames of each step of the explosion in the original. */
static const u8 step_frames[STEPS] = {21, 6, 3, 4, 5, 5, 6, 6, 80};
#define WHITE_STEPS 7
static const Palette *const power_white[WHITE_STEPS] = {
    &pal_samus_power_white_0, &pal_samus_power_white_1, &pal_samus_power_white_2, &pal_samus_power_white_3,
    &pal_samus_power_white_4, &pal_samus_power_white_5, &pal_samus_power_white_6
};
static const Palette *const varia_white[WHITE_STEPS] = {
    &pal_samus_varia_white_0, &pal_samus_varia_white_1, &pal_samus_varia_white_2, &pal_samus_varia_white_3,
    &pal_samus_varia_white_4, &pal_samus_varia_white_5, &pal_samus_varia_white_6
};

static void paint(u16 first, u16 color)
{
    u16 i, colors[16];
    for (i = 0; i < 16; ++i) colors[i] = color;
    PAL_setColors(first, colors, 16, DMA_QUEUE_COPY);
}

/* The drawings face left. */
static Sprite *add(const SpriteDefinition *definition, s16 x, s16 y, u16 palette, bool right)
{
    Sprite *sprite = SPR_addSprite(definition, x, y, TILE_ATTR(palette, TRUE, FALSE, right));
    if (sprite) SPR_setAutoAnimation(sprite, FALSE);
    return sprite;
}

void death_open(Death *d, Game *g)
{
    bool varia = mm_has(&g->progress, MM_ITEM_VARIA), right = !g->player.facing_left;
    s16 x = mm_pixel(g->player.x) + (g->player.hitbox.left + g->player.hitbox.right) / 2 - BODY_WIDTH / 2 - g->camera.x;
    s16 y = mm_pixel(g->player.y) + g->player.hitbox.bottom - BODY_FEET - g->camera.y;
    u16 i, colors[64];
    game_pause(g);
    XGM2_stopPCM(SOUND_PCM_CH1);
    SPR_setVisibility(g->sprite, VISIBLE); /* She may have died in a blink. */
    d->glow = varia ? varia_white : power_white;
    d->colors = varia ? pal_samus_varia_suit.data : pal_samus_power_suit.data;
    memset(colors, 0, sizeof colors);
    memcpy(&colors[32], d->colors, 16 * sizeof(u16));
    fade_to(colors, DARKEN_FRAMES);
    for (i = 0; i < ALONE_FRAMES; ++i) SYS_doVBlankProcess();
    game_close(g);
    SYS_disableInts();
    screen_clear();
    SYS_enableInts();
    SPR_init();
    XGM2_playPCMEx(death_music, sizeof(death_music), SOUND_PCM_CH1, 15, TRUE, FALSE);
    d->body = add(&death_body_sprite, x, y, PAL2, right);
    d->pieces = add(&death_pieces_sprite, x - PIECES_MARGIN_X, y - PIECES_MARGIN_Y, PAL2, right);
    if (d->pieces) { SPR_setVisibility(d->pieces, HIDDEN); SPR_setDepth(d->pieces, SPR_MIN_DEPTH); }
    paint(48, WHITE);
    PAL_setColor(48, 0);
    SPR_update();
    SYS_doVBlankProcess();
    d->frame = d->step = d->white = 0;
    d->left = step_frames[0];
}

static void explode(Death *d)
{
    if (!--d->left) {
        ++d->step;
        d->left = step_frames[d->step];
        /* The armour comes off a white figure; its pieces keep the colours of the suit. */
        if (d->step == 1 && d->body) SPR_setPalette(d->body, PAL3);
        if (d->pieces) {
            SPR_setVisibility(d->pieces, d->step <= PIECES_FRAMES ? VISIBLE : HIDDEN);
            if (d->step <= PIECES_FRAMES) SPR_setFrame(d->pieces, d->step - 1);
        }
    }
    if (d->step < WHITE_STEPS) PAL_setColors(32, d->glow[d->step]->data, 16, DMA_QUEUE_COPY);
    if (d->step) { /* The backdrop goes up a level every three frames. */
        u16 level = ++d->white / 3;
        if (level > 7) level = 7;
        PAL_setColor(0, RGB3_3_3_TO_VDPCOLOR(level, level, level));
    }
}

bool death_step(Death *d)
{
    u16 t = d->frame++;
    if (t >= FLASH_AT && t < FLASH_AT + FLASH_FRAMES) {
        if ((t - FLASH_AT) % YELLOW_CYCLE == 0) paint(32, YELLOW);
        else if ((t - FLASH_AT) % YELLOW_CYCLE == 1) PAL_setColors(32, d->colors, 16, DMA_QUEUE_COPY);
    } else if (t >= FLASH_AT + FLASH_FRAMES) {
        if (d->step == STEPS - 1 && d->left == 1) return TRUE;
        explode(d);
    }
    SPR_update();
    return FALSE;
}

void death_close(Death *d)
{
    d->body = d->pieces = NULL;
    PAL_fadeOutAll(FADE_FRAMES, FALSE);
    SPR_end();
    SYS_doVBlankProcess();
}

void death_screen(Game *g)
{
    static Death death;
    death_open(&death, g);
    while (!death_step(&death)) SYS_doVBlankProcess();
    death_close(&death);
}
