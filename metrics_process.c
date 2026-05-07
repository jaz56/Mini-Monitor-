#include "message.h"
#include <dirent.h>
#include <ctype.h>
#include <stdlib.h>

static int count_real_processes() {
    DIR *dir = opendir("/proc");
    if (dir == NULL) return 100;
    struct dirent *entry;
    int count = 0;
    while ((entry = readdir(dir)) != NULL)
        if (isdigit(entry->d_name[0])) count++;
    closedir(dir);
    return count;
}

int update_process_metrics(AgentState *state) {
    int real = count_real_processes();
    int variation = (rand() % 61) - 30;
    int surge = 0;
    if (rand() % 10 == 0) surge = 50 + rand() % 100;
    int value = real + variation + surge;
    if (value < 0) value = 0;
    state->process_count = value;
    return value;
}
