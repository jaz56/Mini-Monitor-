#include "message.h"
#include <sys/statvfs.h>
#include <stdlib.h>
#include <time.h>

static float demo_offset = 0.0f;

static float get_real_disk_percent() {
    struct statvfs st;
    if (statvfs("/", &st) != 0) return 50.0f;
    unsigned long total = st.f_blocks * st.f_frsize;
    unsigned long avail = st.f_bfree  * st.f_frsize;
    unsigned long used  = total - avail;
    return (float)used / (float)total * 100.0f;
}

float update_disk_metrics(AgentState *state) {
    float real = get_real_disk_percent();
    demo_offset += 0.5f + ((float)(rand() % 16) / 10.0f);
    float value = real + demo_offset;
    if (value > 100.0f) value = 100.0f;
    state->disk_percent = value;
    return value;
}
