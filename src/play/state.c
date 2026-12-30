/* The state of a game that other parts and the tests read, in main memory. */
#include <stdint.h>

#include "game.h"

uint8_t doing;
uint8_t show_balls, show_cross, show_cue, part, cue_back;
was_t was[BALLS];
uint8_t who, scores[2], this_break;
uint16_t goes;
