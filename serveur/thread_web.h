#ifndef THREAD_WEB_H
#define THREAD_WEB_H

#include "serveur.h"
#include "shared_data.h"

#define PORT_WEB 8082

void* thread_web_func(void* arg);

#endif
