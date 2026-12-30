/* The sprites: the balls, those that fall, the cross and the cue. */
#include <stdint.h>
#include <arch/zxn.h>

#include "sprite/sprite.h"
#include "game.h"
#include "view.h"

BANK_ARRAY(uint8_t, pattern, 256);

/* Balls that fall. A ball goes to the middle of the pocket and gets smaller. */
#define FALLS         4
#define FALL_TIME     12                /* frames */
typedef struct {
    int16_t x, y, dx, dy;               /* 4 bits of fraction */
    uint8_t kind, age;
} fall_t;
BANK_ARRAY(fall_t, falls, FALLS);

typedef struct {
    uint16_t x, y;
} place_t;
BANK_ARRAY(place_t, at, BALLS);         /* the corner of each ball in the picture */

static uint8_t *put, *put_end;

static void sprite(uint16_t x, uint16_t y, uint8_t n)
{
    if (put == put_end)
        return;
    *put++ = (uint8_t)x;
    *put++ = (uint8_t)y;
    *put++ = (uint8_t)(x >> 8) & 1;
    *put++ = 0xC0 | n;
    *put++ = (uint8_t)(y >> 8) & 1;
}

uint16_t screen_x(uint16_t x) { return ((x >> 1) + (x >> 3) + 160 + 64) >> 7; }

uint16_t screen_y(uint16_t y) { return (uint16_t)(27264 + 64 - (y >> 1) - (y >> 3)) >> 7; }

static uint16_t between(uint16_t was, uint8_t whole, uint8_t fraction)
{
    int16_t d = (int16_t)(((uint16_t)whole << 8 | fraction) - was);
    uint16_t size = d < 0 ? -d : d;

    size = (uint16_t)((uint32_t)size * part >> 8);
    return d < 0 ? was - size : was + size;
}

/* The nearest first: sprite 0 is on top. */
void *view_sprites(void)
{
    fall_t *f;
    uint8_t n;
    int16_t x, y;
    const ball_t *b;
    place_t *p;
    const int8_t *cx = cue_x, *cy = cue_y;

    put = sprite_bytes;
    put_end = sprite_bytes + SPRITES * 5;
    if (show_cross)
        sprite(screen_x((uint16_t)aim_x << 8), screen_y((uint16_t)aim_y << 8), PATTERN_CROSS);
    if (show_cue) {
        x = (int16_t)screen_x((uint16_t)balls->x << 8 | balls->x_part) + 8 - (int16_t)(((int32_t)cue_dx * cue_back) >> 8);
        y = (int16_t)screen_y((uint16_t)balls->y << 8 | balls->y_part) + 8 - (int16_t)(((int32_t)cue_dy * cue_back) >> 8);
        for (n = 0; n != cue_tiles; ++n)
            sprite((uint16_t)(x + *cx++), (uint16_t)(y + *cy++), PATTERN_CUE + n);
    }
    if (show_balls) {
        for (n = 0, b = balls, p = at; n != BALLS; ++n, ++b, ++p) {
            if (b->state == GONE)
                continue;
            if (b->state) {
                p->x = screen_x(between(was[n].x, b->x, b->x_part));
                p->y = screen_y(between(was[n].y, b->y, b->y_part));
            } else {
                p->x = screen_x((uint16_t)b->x << 8 | b->x_part);
                p->y = screen_y((uint16_t)b->y << 8 | b->y_part);
            }
            sprite(p->x, p->y, PATTERN_BALL + kind[n]);
        }
        for (n = 0, f = falls; n != FALLS; ++n, ++f) {
            if (f->age == FALL_TIME)
                continue;
            sprite((uint16_t)(f->x >> 4), (uint16_t)(f->y >> 4), PATTERN_BALL + f->kind + (f->age < 4 ? 0 : f->age < 8 ? 8 : 16));
            if (f->age < 6) {
                f->x += f->dx;
                f->y += f->dy;
            }
            ++f->age;
        }
        for (n = BALLS, b = balls, p = at; n; --n, ++b, ++p)
            if (b->state != GONE)
                sprite(p->x + 1, p->y + 2, PATTERN_SHADOW);
    }
    while (put != put_end) {
        put[3] = 0x40;                  /* off, with its fifth byte */
        put += 5;
    }
    return 0;
}

void *view_clear(void)
{
    uint8_t n;

    for (n = 0; n != FALLS; ++n)
        falls[n].age = FALL_TIME;
    return 0;
}

void *view_drop(uint8_t n)
{
    fall_t *f = falls;
    uint8_t k;
    int16_t x, y;

    for (k = 0; k != FALLS - 1 && f->age != FALL_TIME; ++k)
        ++f;
    f->x = screen_x(was[n].x) << 4;
    f->y = screen_y(was[n].y) << 4;
    x = f->x < 80 * 16 ? 11 - 8 : f->x > 240 * 16 ? 309 - 8 : 161 - 8;
    if (f->y < 160 * 16)
        y = x == 161 - 8 ? 95 - 8 : 99 - 8;
    else
        y = x == 161 - 8 ? 230 - 8 : 226 - 8;
    f->dx = ((x << 4) - f->x) / 6;
    f->dy = ((y << 4) - f->y) / 6;
    f->kind = kind[n];
    f->age = 0;
    return 0;
}

void *view_start(void)
{
    uint8_t n;

    from_start(PART_SPRITES);
    for (n = 0; n != PATTERNS; ++n) {
        from_take(pattern, 256);
        sp_spr_8bpp_pattern_upload(n, 1, pattern);
    }
    ZXN_WRITE_MMU3(11);                 /* a read of the card needs it */
    load_palette(SET_SPRITES, RPC_SELECT_SPRITES_PALETTE_0);
    sp_spr_transparency_set(TRANSPARENT);
    sp_spr_clip_set(0, 159, 0, 255);
    sp_spr_layers_set(RSLS_SPRITES_VISIBLE | RSLS_SPRITES_OVER_BORDER | RSLS_LAYER_PRIORITY_SLU | 0x40);
    view_clear();
    view_sprites();
    return 0;
}
