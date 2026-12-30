/* The rules: the balls, what counts, and what is a foul. They never draw. docs/map.md
 * has the original's rules, with its names for the values. */
#ifndef RULES_H
#define RULES_H

#include <stddef.h>
#include <stdint.h>

/* The original's block runs from here on. sys.c reads the player's file. */
#define ORIGINAL_FIRST 0x6800
void original_take(uint16_t address, void *to, uint16_t n);

/* Ball 0 is the white one, 1 to 6 are the colours, 7 on are the reds. The worth of a
 * ball is its kind too: 0 white, 1 red, then yellow, green, brown, blue, pink, black. */
#define BALLS         22
#define FIRST_RED     7
#define KIND_WHITE    0
#define KIND_RED      1
#define KIND_YELLOW   2

/* The state of a ball: 0 at rest, GONE when it is not on the table. Anything else is the
 * number of passes until its speed drops. */
#define GONE          0xFF

/* Places have 8 bits of fraction. y grows upwards. A speed is a size and a sign, where
 * 0xFF is minus. */
typedef struct {
    uint8_t x, y;
    uint8_t x_part, y_part;
    uint8_t vx, vy;
    uint8_t vx_minus, vy_minus;
    uint8_t state;
} ball_t;
extern ball_t balls[BALLS];
extern uint8_t kind[BALLS];
extern uint8_t home_x[BALLS], home_y[BALLS];

/* The turn */
extern uint8_t ball_on;         /* the kind that must be hit */
extern uint8_t any_colour;      /* the player says which colour */
extern uint8_t foul;            /* points of the foul of the last shot, 0 when none */
extern uint8_t points;          /* points of the last shot */
extern uint8_t first_hit;       /* the kind that the white ball touched first */
extern uint8_t next_colour;     /* any_colour after this shot, when it is no foul */
extern int8_t spin_x, spin_y;   /* goes to the first ball that touches anything */
extern uint8_t aim_x, aim_y;

/* What a pass did, for the sound and the picture. balls_pass sets them, others clear them. */
#define HEARD_BALL    1
#define HEARD_CUSHION 2
#define HEARD_POCKET  4
extern uint8_t heard;
extern uint8_t heard_speed;     /* the largest speed of what was heard */
extern uint8_t dropped;         /* the ball that went into a pocket last, or GONE */

/* A function in a bank returns a pointer: this makes one of a small number. */
#define ANSWER(v) ((void *)(size_t)(v))

/* Bank rules */
void *rules_start(void);        /* once: the tables of the original */
void *balls_new(void);          /* a new game, with all balls */
void *shot_start(void);
void *shot_speed(void);         /* the white ball goes to aim_x, aim_y with `power` */
extern uint8_t power;
void *balls_pass(void);         /* returns 1 while a ball moves */
void *shot_end(void);
void *turn_ball_on(void);       /* what is on, and the colours come back. 0: no ball is left */
void *aim_free(void);           /* 1: no ball is at aim_x, aim_y */
void *aim_ball(void);           /* the ball at aim_x, aim_y, or GONE */
void *aim_inside(void);         /* 1: aim_x, aim_y is in the D */

#endif
