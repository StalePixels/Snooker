/* The options. The texts are the original's, but for the mouse, which it does not have. */
#include <stdint.h>

#include "game.h"

#define TEXT_OPTIONS    0x68F7
#define TEXT_SUPPORTS   0x6964          /* 17 letters, then the name of the joystick */
#define SUPPORTS_N      17
#define TEXT_KEYBOARD   0x6986
#define TEXT_START      0x69A8
#define TEXT_COPYRIGHT  0x68B0

#define ROW_Y           106
#define ROW_H           16
#define YES_X           208
#define NO_X            256
#define START_Y         186
#define BLINK           (16L * UNITS_50)    /* as FLASH */

typedef struct {
    uint16_t text;
    uint8_t text_n;
    uint16_t yes;
    uint8_t yes_n;
    uint16_t no;
    uint8_t no_n;
} row_t;
static const row_t rows_room[3] = {
    { 0x6901, 20, 0x6917, 3, 0x691D, 2 },
    { 0x6921, 20, 0x6937, 1, 0x693D, 1 },
    { 0x6940, 18, 0x6956, 2, 0x695C, 2 },
};
BANK_TABLE(row_t, rows);
static const char mouse_name_room[5] = { 'M', 'O', 'U', 'S', 'E' };
BANK_TABLE(char, mouse_name);

static void choice(uint16_t address, uint8_t n, uint16_t x, uint8_t y, uint8_t on)
{
    box_restore(x - 4, y - 3, 32, 13);
    if (on)
        box_fill(x - 4, y - 3, ((uint16_t)n << 3) + 7, 13, INDEX_ON);
    text(address, n, x, y, on ? HUE_GOLD : HUE_WHITE | HUE_SHADOW);
}

static void row_show(uint8_t n)
{
    const row_t *r = rows + n;
    uint8_t y = ROW_Y + n * ROW_H, on = options >> n & 1;

    choice(r->yes, r->yes_n, YES_X, y, on);
    choice(r->no, r->no_n, NO_X, y, !on);
}

void *front_menu(void)
{
    uint8_t n, held = 1, bright = 1;
    int32_t left = BLINK;

    scene_draw(SCENE_MENU);
    text(TEXT_OPTIONS, 7, 132, 89, HUE_GOLD | HUE_SHADOW);
    for (n = 0; n != 3; ++n) {
        text(rows[n].text, rows[n].text_n, 34, ROW_Y + n * ROW_H, HUE_WHITE | HUE_SHADOW);
        row_show(n);
    }
    text(TEXT_SUPPORTS, SUPPORTS_N, 72, 157, HUE_WHITE | HUE_SHADOW);
    for (n = 0; n != sizeof mouse_name_room; ++n)
        text_line[n] = mouse_name[n];
    text_n = sizeof mouse_name_room;
    text_line_put(72 + SUPPORTS_N * 8, 157, HUE_WHITE | HUE_SHADOW);
    text(TEXT_KEYBOARD, 22, 72, 168, HUE_WHITE | HUE_SHADOW);
    text(TEXT_START, 17, 92, START_Y, HUE_GOLD | HUE_SHADOW);
    text(TEXT_COPYRIGHT, 23, 68, 243, HUE_WHITE);
    for (;;) {
        left -= tick();
        if (left < 0) {
            left += BLINK;
            bright = !bright;
            text(TEXT_START, 17, 92, START_Y, bright ? HUE_GOLD | HUE_SHADOW : HUE_WHITE | HUE_SHADOW);
        }
        if (!any_key()) {
            held = 0;
            continue;
        }
        if (held)
            continue;
        if (key_down('S') || mouse_click())
            return 0;
        for (n = 0; n != 3; ++n)
            if (key_down('1' + n)) {
                options ^= 1 << n;
                row_show(n);
                held = 1;
            }
    }
}
