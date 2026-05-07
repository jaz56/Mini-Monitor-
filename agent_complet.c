#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <time.h>
#include "message.h"

static AgentState      g_state;
static pthread_mutex_t g_mutex = PTHREAD_MUTEX_INITIALIZER;
static int             udp_sock = -1;
static struct sockaddr_in server_udp_addr;
static struct sockaddr_in server_tcp_addr;

float simulate_cpu();
float simulate_mem();
float simulate_temperature(float current_temp);
float simulate_network(float current_kbps);
float update_disk_metrics(AgentState *state);
int   update_process_metrics(AgentState *state);

void *thread_simulate(void *arg __attribute__((unused))) {
    srand(time(NULL));
    while (1) {
        pthread_mutex_lock(&g_mutex);
        g_state.cpu_percent  = simulate_cpu();
        g_state.mem_percent  = simulate_mem();
        g_state.temperature  = simulate_temperature(g_state.temperature);
        g_state.network_kbps = simulate_network(g_state.network_kbps);
        update_disk_metrics(&g_state);
        update_process_metrics(&g_state);
        pthread_mutex_unlock(&g_mutex);
        sleep(1);
    }
    return NULL;
}

void send_alert_tcp(AgentState *s) {
    int retry = 0;
    while (retry < 5) {
        int sock = socket(AF_INET, SOCK_STREAM, 0);
        if (sock < 0) { retry++; sleep(RECONNECT_DELAY); continue; }
        if (connect(sock, (struct sockaddr*)&server_tcp_addr, sizeof(server_tcp_addr)) < 0) {
            printf("[AGENT] TCP indisponible, reconnexion... (%d/5)\n", retry+1);
            close(sock); retry++; sleep(RECONNECT_DELAY); continue;
        }
        MetricMessage msg;
        memset(&msg, 0, sizeof(msg));
        msg.agent_id      = 2;
        msg.cpu_percent   = s->cpu_percent;
        msg.mem_percent   = s->mem_percent;
        msg.temperature   = s->temperature;
        msg.network_kbps  = s->network_kbps;
        msg.disk_percent  = s->disk_percent;
        msg.process_count = s->process_count;
        msg.is_critical   = 1;
        send(sock, &msg, sizeof(msg), 0);
        printf("[AGENT] CRITIQUE → Alerte TCP envoyee!\n");
        close(sock);
        return;
    }
}

void *thread_send_udp(void *arg __attribute__((unused))) {
    sleep(2);
    udp_sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (udp_sock < 0) { perror("[AGENT] Erreur UDP"); return NULL; }

    while (1) {
        AgentState snapshot;
        pthread_mutex_lock(&g_mutex);
        snapshot = g_state;
        pthread_mutex_unlock(&g_mutex);

        MetricMessage msg;
        memset(&msg, 0, sizeof(msg));
        msg.agent_id      = 2;
        msg.cpu_percent   = snapshot.cpu_percent;
        msg.mem_percent   = snapshot.mem_percent;
        msg.temperature   = snapshot.temperature;
        msg.network_kbps  = snapshot.network_kbps;
        msg.disk_percent  = snapshot.disk_percent;
        msg.process_count = snapshot.process_count;
        msg.is_critical   = 0;

        sendto(udp_sock, &msg, sizeof(msg), 0,
               (struct sockaddr*)&server_udp_addr, sizeof(server_udp_addr));

        printf("[AGENT] UDP → CPU:%.1f%% | RAM:%.1f%% | Temp:%.1f°C | Net:%.1fKB/s | Disk:%.1f%% | Proc:%d\n",
               snapshot.cpu_percent, snapshot.mem_percent,
               snapshot.temperature, snapshot.network_kbps,
               snapshot.disk_percent, snapshot.process_count);

        int critical = (snapshot.cpu_percent   > THRESHOLD_CPU   ||
                        snapshot.mem_percent   > THRESHOLD_MEM   ||
                        snapshot.temperature   > THRESHOLD_TEMP  ||
                        snapshot.disk_percent  > THRESHOLD_DISK  ||
                        snapshot.process_count > THRESHOLD_PROCESS_COUNT);
        if (critical) send_alert_tcp(&snapshot);

        sleep(SEND_INTERVAL);
    }
    return NULL;
}

int main() {
    printf("[AGENT] Demarre — Serveur: %s | UDP:%d | TCP:%d\n",
           SERVER_IP, UDP_PORT, TCP_PORT);

    memset(&server_udp_addr, 0, sizeof(server_udp_addr));
    server_udp_addr.sin_family = AF_INET;
    server_udp_addr.sin_port   = htons(UDP_PORT);
    inet_pton(AF_INET, SERVER_IP, &server_udp_addr.sin_addr);

    memset(&server_tcp_addr, 0, sizeof(server_tcp_addr));
    server_tcp_addr.sin_family = AF_INET;
    server_tcp_addr.sin_port   = htons(TCP_PORT);
    inet_pton(AF_INET, SERVER_IP, &server_tcp_addr.sin_addr);

    memset(&g_state, 0, sizeof(g_state));
    g_state.temperature  = 45.0f;
    g_state.network_kbps = 100.0f;

    pthread_t t_sim, t_udp;
    pthread_create(&t_sim, NULL, thread_simulate, NULL);
    pthread_create(&t_udp, NULL, thread_send_udp, NULL);

    pthread_join(t_sim, NULL);
    pthread_join(t_udp, NULL);

    if (udp_sock >= 0) close(udp_sock);
    return 0;
}
