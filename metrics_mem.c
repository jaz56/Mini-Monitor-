#include <stdlib.h>
#include "message.h"

static float last_mem = 60.0f;

float simulate_mem() {
    float variation = (float)((rand() % 11) - 5);
    last_mem += variation;
    if (last_mem < 0)   last_mem = 0;
    if (last_mem > 100) last_mem = 100;
    return last_mem;
}
