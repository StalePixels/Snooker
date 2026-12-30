/* The picture on Layer 2: scenes, texts and boxes.
 *
 * Layer 2 has 320 x 256 pixels in columns: pixel x, y is at y of the 256 bytes x.
 * PAGE_CLEAN has the same scene with nothing on it, so a text can go away. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>

#include "layer2/layer2.h"
#include "game.h"
#include "view.h"

#define LETTERS       96            /* from the space on: 8 columns each, bit y for row y */
#define FIGURE_H      13

BANK_ARRAY(uint8_t, letters, LETTERS * 8);
BANK_ARRAY(uint16_t, figures, 10 * 8);
BANK_ARRAY(uint8_t, colours, 512);

static uint8_t *column(uint16_t x)
{
    ZXN_WRITE_MMU2(PAGE_L2 + (uint8_t)(x >> 5));
    return SP_PTR(WIN_A | (uint16_t)((uint8_t)x & 31) << 8);
}

static const uint8_t *clean(uint16_t x)
{
    ZXN_WRITE_MMU3(PAGE_CLEAN + (uint8_t)(x >> 5));
    return SP_PTR(WIN_B | (uint16_t)((uint8_t)x & 31) << 8);
}

/* ---- data/scenes.bin ---- */

static uint8_t from_page;
static const uint8_t *from;

void from_start(uint8_t part)
{
    uint32_t at;

    ZXN_WRITE_MMU3(PAGE_SCENES);
    at = *(const uint32_t *)SP_PTR(WIN_B + ((uint16_t)part << 2));
    from_page = PAGE_SCENES + (uint8_t)(at >> 13);
    from = SP_PTR(WIN_B + ((uint16_t)at & 0x1FFF));
    ZXN_WRITE_MMU3(from_page);
}

static uint8_t from_next(void)
{
    uint8_t v = *from++;

    if (from == SP_PTR(WIN_B + 0x2000)) {
        from = SP_PTR(WIN_B);
        ZXN_WRITE_MMU3(++from_page);
    }
    return v;
}

void from_take(uint8_t *to, uint16_t n)
{
    for (; n; --n)
        *to++ = from_next();
}

static void lights(uint8_t on)
{
    uint8_t n = 0;
    const uint8_t *p = colours;

    ZXN_NEXTREG(REG_PALETTE_CONTROL, RPC_SELECT_LAYER_2_PALETTE_0);
    ZXN_NEXTREG(REG_PALETTE_INDEX, 0);
    do {
        ZXN_NEXTREGA(REG_PALETTE_VALUE_16, on ? *p : 0);
        ++p;
        ZXN_NEXTREGA(REG_PALETTE_VALUE_16, on ? *p : 0);
        ++p;
    } while (++n);
}

void *draw_scene(uint8_t scene)
{
    uint8_t page, n, v, *to;

    from_start(PART_LIGHTS);
    for (n = 0; n <= scene; ++n)
        from_take(colours, 512);
    lights(0);
    from_start(scene);
    for (page = 0; page != 10; ++page) {
        ZXN_WRITE_MMU2(PAGE_CLEAN + page);
        to = SP_PTR(WIN_A);
        while (to != SP_PTR(WIN_A + 0x2000)) {
            n = from_next();
            if (n & 128) {
                n -= 125;
                v = from_next();
                do
                    *to++ = v;
                while (--n);
            } else {
                do
                    *to++ = from_next();
                while (n--);
            }
        }
    }
    for (page = 0; page != 10; ++page) {
        ZXN_WRITE_MMU2(PAGE_L2 + page);
        ZXN_WRITE_MMU3(PAGE_CLEAN + page);
        memcpy(SP_PTR(WIN_A), SP_PTR(WIN_B), 0x2000);
    }
    lights(1);
    return 0;
}

void *draw_start(void)
{
    from_start(PART_LETTERS);
    from_take(letters, LETTERS * 8);
    from_take((uint8_t *)figures, 10 * 8 * 2);
    lights(0);
    sp_l2_mode_set(SP_L2_MODE_320, 0);
    sp_l2_320_clip_set(0, 319, 0, 255);
    sp_l2_show();
    return 0;
}

/* ---- boxes ---- */

void *draw_restore(void)
{
    uint16_t n, x = box_x;
    uint8_t *to;

    for (n = box_w; n; --n, ++x) {
        to = column(x) + box_y;
        memcpy(to, clean(x) + box_y, box_h);
    }
    return 0;
}

void *draw_box(void)
{
    uint16_t n, x = box_x;

    for (n = box_w; n; --n, ++x)
        memset(column(x) + box_y, box_index, box_h);
    return 0;
}

/* ---- texts ---- */

#define INDEX_DARK    32

void *draw_text(void)
{
    uint16_t x = text_x;
    uint8_t n, i, bits, before, ink = INDEX(text_ink & 0x7F), *to;
    const uint8_t *g;

    for (n = 0; n != text_n; ++n) {
        g = letters + ((uint16_t)(uint8_t)(text_line[n] - ' ') << 3);
        before = 0;
        for (i = 0; i != 8; ++i, ++x) {
            bits = *g++;
            to = column(x) + text_y;
            if (text_ink & HUE_SHADOW) {
                uint8_t dark = before << 1 & ~bits, *t = to;

                for (; dark; dark >>= 1, ++t)
                    if (dark & 1)
                        *t = INDEX_DARK;
                before = bits;
            }
            {
                uint8_t c = ink;

                for (; bits; bits >>= 1, ++to, ++c)
                    if (bits & 1)
                        *to = c;
            }
        }
    }
    return 0;
}

/* Large figures: text_line has their values. */
void *draw_figures(void)
{
    uint16_t x = text_x, bits;
    uint8_t n, i, k, *to;
    const uint16_t *g;

    for (n = 0; n != text_n; ++n, x += 2) {
        g = figures + ((uint16_t)(uint8_t)text_line[n] << 3);
        for (i = 0; i != 8; ++i, ++x) {
            bits = *g++;
            to = column(x) + text_y;
            for (k = 0; k != FIGURE_H; ++k, ++to, bits >>= 1)
                if (bits & 1)
                    *to = INDEX(HUE_GOLD) + (k >> 1);
        }
    }
    return 0;
}
