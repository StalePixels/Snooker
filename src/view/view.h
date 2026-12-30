/* What the files of bank view give each other. */
#ifndef VIEW_H
#define VIEW_H

#include <stdint.h>

void from_start(uint8_t part);          /* a part of data/scenes.bin */
void from_take(uint8_t *to, uint16_t n);

/* The patterns of the sprites, in the order of tools/art/sprites.py. */
#define PATTERN_BALL    0               /* by kind, then two sizes less */
#define PATTERN_SHADOW  24
#define PATTERN_CROSS   25
#define PATTERNS        26
#define PATTERN_CUE     26              /* cue.c makes these */
#define CUE_TILES       24
#define TRANSPARENT     0xE3
#define INDEX_CUE       76

/* The middle of a ball in the picture is at 9.25 + 1.25 x and 221 - 1.25 y. These give it
 * less 8, the corner of its sprite. A place has 8 bits of fraction. */
uint16_t screen_x(uint16_t x);
uint16_t screen_y(uint16_t y);

/* The tiles of the cue: where each one is, from the middle of the white ball. */
extern uint8_t cue_tiles;
extern int8_t *cue_x, *cue_y;
extern int16_t cue_dx, cue_dy;          /* the way to the ball, of 256 */

#endif
