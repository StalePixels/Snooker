/* The way of the balls: one pass moves each ball once, by the original's rules. */
#include <stdint.h>
#include "rules.h"
#include "real.h"

/* Where the table ends for the place of a ball, and where its pockets are. */
#define LEFT          7
#define RIGHT         234
#define LOW           2
#define HIGH          92
#define CORNER_LOW    4         /* on the short sides */
#define CORNER_HIGH   89
#define CORNER_LEFT   12        /* on the long sides */
#define CORNER_RIGHT  230
#define MIDDLE_LEFT   118
#define MIDDLE_RIGHT  126

#define TOUCH         6         /* two balls touch when both distances are below this */
#define SLOWS         18        /* passes from one loss of speed to the next */
#define FIRST_SLOWS   10
#define KEEPS         0xE6      /* of 256: what a loss leaves */
#define FOUL_LEAST    4

static uint8_t n;               /* the ball that moves */
static ball_t *b;

static uint8_t distance(uint8_t a, uint8_t b) { return a < b ? b - a : a - b; }

static uint8_t slower(uint8_t v)
{
    return v & 0xFC ? (uint8_t)((uint16_t)v * KEEPS >> 8) : v;
}

static void foul_add(uint8_t worth)
{
    if (worth < ball_on)
        worth = ball_on;
    if (worth < FOUL_LEAST)
        worth = FOUL_LEAST;
    if (worth > foul)
        foul = worth;
}

static void hear(uint8_t what)
{
    uint8_t v = b->vx > b->vy ? b->vx : b->vy;

    heard |= what;
    if (v > heard_speed)
        heard_speed = v;
}

static void pocket(void)
{
    uint8_t worth = kind[n];

    b->state = GONE;
    dropped = n;
    hear(HEARD_POCKET);
    if (first_hit == worth && ball_on == worth) {
        points += worth;
        next_colour = any_colour ^ 1;
    } else
        foul_add(worth);
}

static void spin_one(uint8_t *v, uint8_t *minus, int8_t spin)
{
    int16_t s = (*minus ? -(int16_t)*v : (int16_t)*v) + spin;

    *minus = s < 0 ? 0xFF : 0;
    *v = (uint8_t)(s < 0 ? -s : s);
}

static void spin(void)
{
    spin_one(&b->vx, &b->vx_minus, spin_x);
    spin_one(&b->vy, &b->vy_minus, spin_y);
    spin_x = spin_y = 0;
}

static void speed_from(uint8_t *v, uint8_t *minus, const real_t *r)
{
    int16_t s = real_round(r);

    *minus = s < 0 ? 0xFF : 0;
    *v = (uint8_t)(s < 0 ? -s : s);
}

static int16_t apart(uint8_t a, uint8_t a_part, uint8_t b, uint8_t b_part)
{
    return (int16_t)(((uint16_t)a << 8 | a_part) - ((uint16_t)b << 8 | b_part));
}

/* Ball n runs into ball m. m takes the speed along the line between them, and n keeps the
 * rest. */
static real_t across, along, turned, vx, vy, dx, dy;

static void touch(uint8_t m)
{
    ball_t *c = balls + m;
    int16_t x, y, sx, sy;
    int32_t square;

    hear(HEARD_BALL);
    if (n == 0 && first_hit == 0)
        first_hit = kind[m];
    x = apart(c->x, c->x_part, b->x, b->x_part);
    y = apart(c->y, c->y_part, b->y, b->y_part);
    sx = b->vx_minus ? -(int16_t)b->vx : b->vx;
    sy = b->vy_minus ? -(int16_t)b->vy : b->vy;
    square = (int32_t)x * x + (int32_t)y * y;
    if (!square)
        square = 1;                         /* the original stops with an error */
    real_from(&across, (int32_t)y * sx - (int32_t)x * sy);
    real_from(&along, square);
    real_divide(&turned, &across, &along);
    real_from(&dx, x);
    real_from(&dy, y);
    real_from(&vx, sx);
    real_from(&vy, sy);
    real_multiply(&across, &turned, &dy);   /* what n keeps in x */
    real_multiply(&along, &turned, &dx);    /* and in y, with the other sign */
    b->state = 1;
    c->state = 1;
    speed_from(&b->vx, &b->vx_minus, &across);
    along.minus ^= 1;
    speed_from(&b->vy, &b->vy_minus, &along);
    along.minus ^= 1;
    across.minus ^= 1;
    real_add(&turned, &vx, &across);
    speed_from(&c->vx, &c->vx_minus, &turned);
    real_add(&turned, &vy, &along);
    speed_from(&c->vy, &c->vy_minus, &turned);
    spin();
}

static uint16_t step(uint8_t at, uint8_t part, uint8_t v, uint8_t minus)
{
    uint16_t d = (uint16_t)v * 10, p = (uint16_t)at << 8 | part;

    return minus ? p - d : p + d;
}

static void move(void)
{
    uint16_t p, q;
    uint8_t x, y, m;
    ball_t *c;

    if (!--b->state) {
        b->state = SLOWS;
        b->vy = slower(b->vy);
        b->vx = slower(b->vx);
        if ((uint8_t)(b->vy + b->vx) < 8) {     /* a sum of 256 stops it too: a fault */
            b->state = 0;
            return;
        }
    }
    p = step(b->x, b->x_part, b->vx, b->vx_minus);
    q = step(b->y, b->y_part, b->vy, b->vy_minus);
    b->x_part = (uint8_t)p;
    b->y_part = (uint8_t)q;
    x = p >> 8;
    y = q >> 8;
    if (x >= RIGHT || x < LEFT) {
        if (y < CORNER_LOW || y >= CORNER_HIGH)
            pocket();
        else
            hear(HEARD_CUSHION);
        b->vx_minus ^= 0xFF;
        spin();
        return;
    }
    if (y >= HIGH || y < LOW) {
        if (x < CORNER_LEFT || x >= CORNER_RIGHT || (x >= MIDDLE_LEFT && x < MIDDLE_RIGHT))
            pocket();
        else
            hear(HEARD_CUSHION);
        b->vy_minus ^= 0xFF;
        spin();
        return;
    }
    for (m = 0, c = balls; m != BALLS; ++m, ++c)
        if (c->state != GONE && m != n && distance(x, c->x) < TOUCH && distance(y, c->y) < TOUCH) {
            touch(m);
            return;
        }
    b->x = x;
    b->y = y;
}

void *balls_pass(void)
{
    uint8_t moves = 0;

    for (n = 0, b = balls; n != BALLS; ++n, ++b)
        if (b->state && b->state != GONE) {
            moves = 1;
            move();
        }
    return ANSWER(moves);
}

/* ---- the shot ---- */

/* d * power / the distance, to the nearest whole number. With square = distance^2, n is
 * right while (n - 1/2)^2 * square <= (d * power)^2. */
static uint8_t part_of(uint8_t d, uint32_t square)
{
    uint32_t want = (uint32_t)((uint16_t)d * power), quarter = (square + 3) >> 2;
    uint8_t v = 0, bit, t;

    want *= want;
    for (bit = 128; bit; bit >>= 1) {
        t = v | bit;
        if (t <= power && (uint32_t)((uint16_t)t * (uint8_t)(t - 1)) * square + quarter <= want)
            v = t;
    }
    return v;
}

void *shot_speed(void)
{
    uint8_t x = distance(aim_x, balls->x), y = distance(aim_y, balls->y);
    uint32_t square = (uint32_t)((uint16_t)x * x) + (uint16_t)y * y;

    balls->vx_minus = aim_x < balls->x ? 0xFF : 0;
    balls->vy_minus = aim_y < balls->y ? 0xFF : 0;
    balls->vx = balls->vy = 0;
    if (square) {                           /* the original stops with an error */
        balls->vx = part_of(x, square);
        balls->vy = part_of(y, square);
    }
    if (!balls->vx)
        balls->vx_minus = 0;
    if (!balls->vy)
        balls->vy_minus = 0;
    balls->state = FIRST_SLOWS;
    return 0;
}

void *shot_start(void)
{
    first_hit = foul = next_colour = points = 0;
    return 0;
}

void *shot_end(void)
{
    if (!first_hit || first_hit != ball_on)
        foul_add(first_hit);
    any_colour = foul ? 0 : next_colour;
    return 0;
}
