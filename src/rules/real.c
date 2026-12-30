/* The ROM's arithmetic: see real.h. */
#include "real.h"

#define TOP 0x80000000UL

void real_from(real_t *r, int32_t v)
{
    uint32_t m;
    int8_t e = 32;

    r->minus = v < 0;
    m = v < 0 ? 0 - (uint32_t)v : (uint32_t)v;
    if (m)
        while (!(m & TOP)) {
            m <<= 1;
            --e;
        }
    r->m = m;
    r->e = e;
}

/* The ROM rounds with the 33rd bit only when the first one is set. That is a fault of the
 * ROM, and it decides halves. */
void real_divide(real_t *r, const real_t *a, const real_t *b)
{
    uint32_t rest = a->m, by = b->m, q = 0;
    uint8_t n, bit, over = 0, first = 0;

    r->minus = a->minus ^ b->minus;
    r->e = a->e - b->e + 1;
    if (!rest) {
        r->m = 0;
        return;
    }
    for (n = 0; ; ++n) {
        bit = over || rest >= by;
        if (bit)
            rest -= by;
        if (n == 0)
            first = bit;
        if (n == 32)
            break;
        q = q << 1 | bit;
        over = (rest & TOP) != 0;
        rest <<= 1;
    }
    if (first) {
        if (bit && !++q) {
            q = TOP;
            ++r->e;
        }
    } else {
        q = q << 1 | bit;
        --r->e;
    }
    r->m = q;
}

void real_multiply(real_t *r, const real_t *a, const real_t *b)
{
    uint16_t ah = (uint16_t)(a->m >> 16), al = (uint16_t)a->m, bh = (uint16_t)(b->m >> 16), bl = (uint16_t)b->m;
    uint32_t low = (uint32_t)al * bl, mid = (uint32_t)ah * bl, high = (uint32_t)ah * bh, other = (uint32_t)al * bh;
    int8_t e = a->e + b->e;

    r->minus = a->minus ^ b->minus;
    if (!a->m || !b->m) {
        r->m = 0;
        r->e = 0;
        return;
    }
    mid += low >> 16;                       /* cannot carry */
    other += mid & 0xFFFF;
    high += (mid >> 16) + (other >> 16);
    low = other << 16 | (low & 0xFFFF);
    if (!(high & TOP)) {
        high = high << 1 | (low & TOP ? 1 : 0);
        low <<= 1;
        --e;
    }
    if (low & TOP && !++high) {
        high = TOP;
        ++e;
    }
    r->m = high;
    r->e = e;
}

/* A sum in 40 bits, as the ROM has it: the sign in `high`, the rest in `low`. */
typedef struct {
    uint32_t low;
    int8_t high;
} wide_t;

static void wide_from(wide_t *w, const real_t *a)
{
    w->low = a->minus ? 0 - a->m : a->m;
    w->high = a->minus ? -1 : 0;
}

/* Halves go up. */
static void wide_right(wide_t *w, uint8_t n)
{
    uint8_t out = 0;

    if (n > 32) {
        w->low = 0;
        w->high = 0;
        return;
    }
    for (; n; --n) {
        out = (uint8_t)w->low & 1;
        w->low = w->low >> 1 | (w->high & 1 ? TOP : 0);
        w->high >>= 1;
    }
    if (out && !++w->low)
        w->high = 0;                        /* it was -1 of the smallest unit */
}

void real_add(real_t *r, const real_t *a, const real_t *b)
{
    wide_t x, y;
    const real_t *big = a, *small = b;
    int8_t e;

    if (!a->m)
        big = b;
    if (!a->m || !b->m) {
        r->m = big->m;
        r->e = big->e;
        r->minus = big->minus;
        return;
    }
    if (b->e > a->e) {
        big = b;
        small = a;
    }
    e = big->e;
    wide_from(&x, big);
    wide_from(&y, small);
    wide_right(&y, (uint8_t)(e - small->e));
    x.low += y.low;
    x.high += y.high + (x.low < y.low);
    if (x.high != 0 && x.high != -1) {
        wide_right(&x, 1);
        ++e;
    }
    r->minus = x.high < 0;
    if (r->minus) {
        x.low = 0 - x.low;
        if (!x.low) {
            x.low = TOP;
            ++e;
        }
    }
    if (x.low)
        while (!(x.low & TOP)) {
            x.low <<= 1;
            --e;
        }
    r->m = x.low;
    r->e = e;
}

int16_t real_round(const real_t *r)
{
    static const real_t half = { TOP, 0, 0 };
    real_t s;
    uint16_t v;
    uint8_t part;

    if (!r->m)
        return 0;
    real_add(&s, r, &half);
    if (!s.m)
        return 0;
    if (s.e <= 0)
        return s.minus ? -1 : 0;
    v = (uint16_t)(s.m >> 16) >> (16 - s.e);                /* below 32768 here */
    if (!s.minus)
        return (int16_t)v;
    part = (s.m << s.e) != 0;
    return -(int16_t)v - part;
}
