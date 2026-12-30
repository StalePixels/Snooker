/* The rules on this computer, for the tests. */
#include <string.h>
#include "rules.h"

static unsigned char tape[65536];

void original_take(uint16_t address, void *to, uint16_t n) { memcpy(to, tape + address, n); }
void host_tape(const unsigned char *from, int n) { memcpy(tape + ORIGINAL_FIRST, from, n); }
