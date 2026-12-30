/* The cue. It is drawn once for each shot, along the line of the shot, into tiles that
 * become sprites. The sprites then move together. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>

#include "sprite/sprite.h"
#include "game.h"
#include "view.h"

#define LENGTH        104               /* pixels */
#define SIDE          8                 /* tiles of the box it is in, 128 pixels */
#define NONE          0xFF

static int8_t cue_x_room[CUE_TILES], cue_y_room[CUE_TILES];
int8_t *cue_x = cue_x_room, *cue_y = cue_y_room;
BANK_ARRAY(uint8_t, tile_at, SIDE * SIDE);
uint8_t cue_tiles;
int16_t cue_dx, cue_dy;

static uint8_t root(uint16_t n)
{
    uint8_t r = 0, bit;

    for (bit = 128; bit; bit >>= 1)
        if ((uint16_t)(uint8_t)(r | bit) * (uint8_t)(r | bit) <= n)
            r |= bit;
    return r;
}

/* The box starts at -base from the ball. */
static uint8_t base_x, base_y;

static void dot(uint8_t x, uint8_t y, uint8_t c)
{
    uint8_t cell = (y >> 4) * SIDE + (x >> 4), t;

    if ((x | y) & 128)
        return;
    t = tile_at[cell];
    if (t == NONE) {
        if (cue_tiles == CUE_TILES)
            return;
        t = tile_at[cell] = cue_tiles++;
        cue_x[t] = (int8_t)((x & 0xF0) - base_x);
        cue_y[t] = (int8_t)((y & 0xF0) - base_y);
    }
    *SP_PTR(WIN_A + ((uint16_t)t << 8 | (y & 15) << 4 | (x & 15))) = c;
}

/* The colour at `along` pixels from the tip. across is 0 at the light side, 3 at the dark. */
static uint8_t shade(uint8_t along, uint8_t across)
{
    if (along < 2)
        return INDEX_CUE + (across > 1);
    if (along < 5)
        return INDEX_CUE + 2;
    if (along > 72)
        return INDEX_CUE + (across == 0 ? 5 : across == 3 ? 7 : 6);
    return INDEX_CUE + 3 + (across > 1) + (across > 2);
}

void *cue_make(void)
{
    int16_t dx = (int16_t)aim_x - balls->x, dy = (int16_t)balls->y - aim_y;
    int16_t x, y, half, side, step;
    uint8_t r = root((uint16_t)(dx * dx) + (uint16_t)(dy * dy)), s, k, across;

    cue_tiles = 0;
    if (!r)
        return 0;
    cue_dx = (int16_t)(((int32_t)dx << 8) / r);
    cue_dy = (int16_t)(((int32_t)dy << 8) / r);
    base_x = cue_dx > 0 ? 119 : 8;
    base_y = cue_dy > 0 ? 119 : 8;
    ZXN_WRITE_MMU2(PAGE_CUE);
    memset(SP_PTR(WIN_A), TRANSPARENT, CUE_TILES * 256);
    memset(tile_at, NONE, SIDE * SIDE);
    /* the light comes from above: the upper side is first */
    side = cue_dx < 0 ? -1 : 1;
    for (s = 0; s != LENGTH * 2; ++s) {         /* half pixels along it */
        half = 256 + s * 2;                     /* from 2 pixels wide to more than 5 */
        x = ((int16_t)base_x << 7) - (int16_t)((int32_t)cue_dx * s / 4);
        y = ((int16_t)base_y << 7) - (int16_t)((int32_t)cue_dy * s / 4);
        step = half / 4;                        /* 9 dots over the width, in 1/128 */
        for (k = 0; k != 9; ++k) {
            int16_t o = (int16_t)(k - 4) * step / 2;

            across = k < 2 ? 0 : k < 5 ? 1 : k < 7 ? 2 : 3;
            dot((uint8_t)((uint16_t)(x - (int16_t)((int32_t)cue_dy * o * side >> 8) + 64) >> 7),
                (uint8_t)((uint16_t)(y + (int16_t)((int32_t)cue_dx * o * side >> 8) + 64) >> 7), shade(s >> 1, across));
        }
    }
    sp_spr_8bpp_pattern_upload(PATTERN_CUE, cue_tiles, SP_PTR(WIN_A));
    return 0;
}
