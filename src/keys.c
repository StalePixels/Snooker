/* The keyboard, the Kempston joystick and the mouse. The original's table says which keys do what.
 * It takes one key at a time, and here all that are down count together. */
#include <stdint.h>
#include <z80.h>

#include "input/input.h"
#include "game.h"

#define KEYS          0x73E5        /* in the original: 7 keys each for left, right, up, down, 3 for fire */
#define KEYS_N        31
#define OPTIONS       0x69D8

uint8_t options;

static struct {
    uint8_t row, bit, does;
} keys[KEYS_N];
static uint8_t rows[8];

/* The keys of each half row, from the edge of the keyboard to its middle. */
static const char layout[] = "\1ZXCVASDFGQWERT1234509876POIUY\2LKJH \3MNB";

static uint8_t place(char c)
{
    uint8_t n;

    for (n = 0; layout[n] != c; ++n)
        ;
    return n;
}

void keys_start(void)
{
    uint8_t n, at, does = KEY_LEFT;

    options = orig8(OPTIONS);
    for (n = 0; n != KEYS_N; ++n) {
        if (n && n % 7 == 0)
            does <<= 1;
        at = place((char)orig8(KEYS + n));
        keys[n].row = at / 5;
        keys[n].bit = 1 << at % 5;
        keys[n].does = does;
    }
}

static uint8_t rows_read(void)
{
    uint8_t n, all = 0;
    uint16_t port = 0xFEFE;

    for (n = 0; n != 8; ++n) {
        rows[n] = (uint8_t)~z80_inp(port) & 0x1F;
        all |= rows[n];
        port = port << 1 | 0x0100;
        port = (port & 0xFF00) | 0xFE;
    }
    return all;
}

/* The framework keeps a place inside an area. Only the way from the middle counts here. */
#define AREA          2000
static sp_mouse_t mouse;
int16_t mouse_dx, mouse_dy;

void mouse_read(void)
{
    mouse.x = mouse.y = AREA / 2;
    sp_mouse_update(&mouse, AREA, AREA);
    mouse_dx = mouse.x - AREA / 2;
    mouse_dy = AREA / 2 - mouse.y;
}

uint8_t mouse_click(void) { return mouse.held & SP_MOUSE_LEFT; }

static uint8_t joystick(void) { return options & OPTION_KEMPSTON ? z80_inp(0x1F) & 0x1F : 0; }

uint8_t any_key(void) { return rows_read() | joystick() | mouse.held; }

uint8_t controls_read(void)
{
    uint8_t n, k = 0, j = joystick();

    rows_read();
    for (n = 0; n != KEYS_N; ++n)
        if (rows[keys[n].row] & keys[n].bit)
            k |= keys[n].does;
    if (j & 1)
        k |= KEY_RIGHT;
    if (j & 2)
        k |= KEY_LEFT;
    if (j & 4)
        k |= KEY_DOWN;
    if (j & 8)
        k |= KEY_UP;
    if (j & 16 || mouse_click())
        k |= KEY_FIRE;
    return k;
}

uint8_t key_down(char c)
{
    uint8_t at = place(c);

    rows_read();
    return rows[at / 5] >> at % 5 & 1;
}

void keys_up(uint8_t fiftieths)
{
    uint32_t left = FIFTIETHS(fiftieths);
    uint16_t t;

    while (left) {
        t = tick();
        if (any_key())
            left = FIFTIETHS(fiftieths);
        else
            left = left > t ? left - t : 0;
    }
}

void key_wait(void)
{
    while (!any_key())
        tick();
}
