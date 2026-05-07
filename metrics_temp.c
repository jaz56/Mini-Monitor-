#include <stdio.h>
#include <stdlib.h>
#include "message.h"

float simulate_temperature(float current_temp) {
    FILE *f = fopen("/sys/class/thermal/thermal_zone0/temp", "r");
    if (f) {
        int raw;
        fscanf(f, "%d", &raw);
        fclose(f);
        return raw / 1000.0f;
    }
    float delta = ((float)(rand() % 80) - 20) / 10.0f;
    float new_temp = current_temp + delta;
    if (new_temp < 30.0f)  new_temp = 30.0f;
    if (new_temp > 100.0f) new_temp = 100.0f;
    return new_temp;
}
