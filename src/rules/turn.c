/* What is on, where the colours go back to, and the places that a player may take. */
#include <string.h>
#include "rules.h"

#define KINDS         0x6C2F        /* in the original: a byte for each ball */
#define HOMES_X       0x6C03
#define HOMES_Y       0x6C19

#define NEAR          7
#define REDS_SEEN     10            /* the original looks at the first ten reds only: a fault */
#define COLOURS       6
#define HOMES_USED    8             /* the white's, the colours', and the first red's */

#define D_X           64
#define D_Y           50
#define D_SQUARE      600
#define D_RIGHT       62

void *rules_start(void)
{
    original_take(KINDS, kind, BALLS);
    original_take(HOMES_X, home_x, BALLS);
    original_take(HOMES_Y, home_y, BALLS);
    return 0;
}

void *balls_new(void)
{
    const uint8_t *x = home_x, *y = home_y;
    ball_t *b;

    memset(balls, 0, sizeof balls);
    for (b = balls; b != balls + BALLS; ++b) {
        b->x = *x++;
        b->y = *y++;
    }
    balls->state = GONE;
    any_colour = foul = points = 0;
    ball_on = GONE;
    return 0;
}

static uint8_t distance(uint8_t a, uint8_t b) { return a < b ? b - a : a - b; }

static uint8_t ball_near(uint8_t x, uint8_t y)
{
    uint8_t n;
    const ball_t *b = balls;

    for (n = 0; n != BALLS; ++n, ++b)
        if (b->state != GONE && distance(x, b->x) < NEAR && distance(y, b->y) < NEAR)
            return n;
    return GONE;
}

/* A colour goes to its own home. When a ball is there, it takes the next home that is
 * free, and after the first red's comes the white's. When none is free it goes home all the
 * same, where the original searches for ever. */
static void colour_back(uint8_t n)
{
    uint8_t at = n, tries, x, y;
    const uint8_t *hx, *hy;
    ball_t *b = balls + n;

    for (tries = HOMES_USED + 1; ; at = (at + 1) & (HOMES_USED - 1)) {
        hx = home_x + at;
        hy = home_y + at;
        x = *hx;
        y = *hy;
        if (!--tries || ball_near(x, y) == GONE)
            break;
    }
    b->x = x;
    b->y = y;
    b->state = 0;
}

void *turn_ball_on(void)
{
    uint8_t n;

    for (n = FIRST_RED; n != FIRST_RED + REDS_SEEN; ++n)
        if (balls[n].state != GONE)
            break;
    if (n != FIRST_RED + REDS_SEEN || any_colour) {
        n = 1;
        ball_on = KIND_RED;
    } else {
        any_colour = 1;
        for (n = 1; balls[n].state == GONE; ++n)
            if (n == COLOURS)
                return 0;
        ball_on = kind[n];
    }
    for (; n <= COLOURS; ++n)
        if (balls[n].state == GONE)
            colour_back(n);
    return ANSWER(1);
}

void *aim_ball(void) { return ANSWER(ball_near(aim_x, aim_y)); }

void *aim_free(void) { return ANSWER(ball_near(aim_x, aim_y) == GONE); }

void *aim_inside(void)
{
    uint8_t x = distance(aim_x, D_X), y = distance(aim_y, D_Y);

    return ANSWER(aim_x < D_RIGHT && (uint16_t)x * x + (uint16_t)y * y < D_SQUARE);
}
