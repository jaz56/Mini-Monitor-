#ifndef SERVEUR_H
#define SERVEUR_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <semaphore.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <time.h>
#include <signal.h>
#include "message.h"

#define MAX_AGENTS      3
#define MAX_ALERTES     100
#define MAX_HISTORIQUE  30
#define REFRESH_RATE    1

// Seuils
#define SEUIL_CPU       90.0
#define SEUIL_MEM       85.0
#define SEUIL_TEMP      85.0
#define SEUIL_DISQUE    90.0
#define SEUIL_PROCESS   300

typedef struct {
    int  agent_id;
    char message[256];
    char timestamp[32];
} Alerte;

typedef struct {
    // Métriques actuelles
    MetricMessage agents[MAX_AGENTS];
    int           agent_connecte[MAX_AGENTS];
    time_t        last_update[MAX_AGENTS];

    // ── HISTORIQUE ────────────────────────────────
    float historique_cpu[MAX_AGENTS][MAX_HISTORIQUE];
    float historique_mem[MAX_AGENTS][MAX_HISTORIQUE];
    int   hist_index[MAX_AGENTS];

    // Alertes
    Alerte alertes[MAX_ALERTES];
    int    nb_alertes;

    // Synchronisation
    pthread_mutex_t mutex;
    pthread_cond_t  cond_alerte;
    int             nouvelle_alerte;

} SharedData;

extern SharedData shared;

#endif
