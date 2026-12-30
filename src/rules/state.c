/* The state of the rules, in main memory. */
#include "rules.h"

ball_t balls[BALLS];
uint8_t kind[BALLS], home_x[BALLS], home_y[BALLS];
uint8_t ball_on, any_colour, foul, points, first_hit, next_colour, power, aim_x, aim_y;
int8_t spin_x, spin_y;
uint8_t heard, heard_speed, dropped;
