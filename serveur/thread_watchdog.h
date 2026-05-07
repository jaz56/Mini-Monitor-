#ifndef THREAD_WATCHDOG_H
#define THREAD_WATCHDOG_H

#include "serveur.h"
#include "shared_data.h"

#define TIMEOUT_AGENT 10  // secondes sans données

void* thread_watchdog_func(void* arg);

#endif

