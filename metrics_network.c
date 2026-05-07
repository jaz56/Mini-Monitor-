#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "message.h"

float simulate_network(float current_kbps) {
    FILE *f = fopen("/proc/net/dev", "r");
    if (f) {
        char line[256];
        unsigned long rx = 0;
        static unsigned long last_rx = 0;
        while (fgets(line, sizeof(line), f)) {
            if (strstr(line, "ens33") || strstr(line, "eth0")) {
                sscanf(line, "%*s %lu", &rx);
                break;
            }
        }
        fclose(f);
        float kbps = (rx - last_rx) / 1024.0f;
        last_rx = rx;
        if (kbps < 0)    kbps = 0;
        if (kbps > 1000) kbps = 1000;
        return kbps;
    }
    float delta = ((float)(rand() % 100) - 40) / 10.0f;
    float new_kbps = current_kbps + delta;
    if (new_kbps < 0.0f)    new_kbps = 0.0f;
    if (new_kbps > 1000.0f) new_kbps = 1000.0f;
    return new_kbps;
}
