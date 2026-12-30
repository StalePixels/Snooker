/* The arithmetic of src/rules/real.c with fixed numbers, and some shots, for z80.py. */
#include <stdio.h>
#include "real.h"
#include "rules.h"

static uint32_t seed = 1;
static uint16_t next(void)
{
    seed = seed * 1103515245UL + 12345;
    return (uint16_t)(seed >> 12);
}
static void show(const real_t *r) { printf(" %08lx %d %d", (unsigned long)r->m, r->m ? r->e : 0, r->m ? r->minus & 1 : 0); }

void original_take(uint16_t address, void *to, uint16_t n) { (void)address; (void)to; (void)n; }

/* A shot into a row of balls. Each pass gives a sum over all bytes of the balls. */
static void shot(uint8_t straight)
{
    uint8_t n, k, moves;
    uint16_t sum, pass = 0;
    const uint8_t *p;

    for (n = 0; n != BALLS; ++n) {
        kind[n] = n < 7 ? (n ? n + 1 : 0) : 1;
        balls[n].x = 20 + n * 9;
        balls[n].y = straight ? 40 : 10 + (next() & 63);
        balls[n].x_part = balls[n].y_part = balls[n].state = 0;
        balls[n].vx = balls[n].vy = balls[n].vx_minus = balls[n].vy_minus = 0;
    }
    ball_on = 1;
    any_colour = 0;
    spin_x = spin_y = 0;
    k = 1 + (next() & 15);
    aim_x = balls[k].x;
    aim_y = balls[k].y;
    power = 60 + (next() & 127);
    if (power > 184)
        power = 184;
    shot_start();
    shot_speed();
    do {
        moves = (uint8_t)(size_t)balls_pass();
        for (p = (const uint8_t *)balls, sum = 0, k = 0; k != 198; ++k)
            sum = (sum << 1 | sum >> 15) ^ p[k];
        printf("%u %04x %02x %d %d\n", ++pass, sum, heard, foul, points);
        heard = 0;
    } while (moves && pass != 40);
}

int main(void)
{
    real_t a, b, q, r;
    int16_t n;

    for (n = 0; n != 100; ++n) {
        int32_t x = (int32_t)((uint32_t)next() << (next() & 7)), y = (int32_t)((uint32_t)next() << (next() & 7)) + 1;
        int16_t k = next() & 2047;

        if ((n & 7) == 3)                   /* straight lines have a 0 */
            x = 0;
        if (next() & 1)
            x = -x;
        if (next() & 1)
            k = -k;
        real_from(&a, x);
        real_from(&b, y);
        printf("%d", n);
        show(&a);
        real_divide(&q, &a, &b);
        show(&q);
        if ((n & 7) == 5)
            k = 0;
        real_from(&b, k);
        real_multiply(&r, &q, &b);
        show(&r);
        real_from(&a, (int32_t)(next() & 255) - 128);
        real_add(&b, &a, &r);
        show(&b);
        if (b.e < 14)
            printf(" %d", real_round(&b));
        printf("\n");
    }
    for (n = 0; n != 4; ++n)
        shot(n & 1);
    return 0;
}
