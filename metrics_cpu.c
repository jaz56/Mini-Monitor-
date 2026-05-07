#include <stdlib.h>
#include "message.h"

static float last_cpu = 45.0f;

float simulate_cpu() {
    float variation = (float)((rand() % 21) - 10);
    last_cpu += variation;
    if (last_cpu < 0)   last_cpu = 0;
    if (last_cpu > 100) last_cpu = 100;
    return last_cpu;
}
