/* Numbers with a fraction, with the ROM's rounding: the original works out each touch of
 * two balls with the ROM's calculator, and half a unit there decides how a ball goes on. */
#ifndef REAL_H
#define REAL_H

#include <stdint.h>

/* The value is m / 2^32 * 2^e, with the top bit of m set. m is 0 for the value 0. */
typedef struct {
    uint32_t m;
    int8_t e;
    uint8_t minus;
} real_t;

void real_from(real_t *r, int32_t v);
void real_divide(real_t *r, const real_t *a, const real_t *b);          /* b is not 0 */
void real_multiply(real_t *r, const real_t *a, const real_t *b);
void real_add(real_t *r, const real_t *a, const real_t *b);
int16_t real_round(const real_t *r);                                    /* halves go up */

#endif
