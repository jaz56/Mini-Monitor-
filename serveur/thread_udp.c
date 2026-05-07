#include "thread_udp.h"
#include "shared_data.h"

void* thread_udp_func(void* arg) {
    printf("[UDP] ✅ Thread démarré — port %d\n",
           SERVER_PORT_UDP);

    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        perror("[UDP] ❌ Erreur socket");
        pthread_exit(NULL);
    }

    struct sockaddr_in servaddr;
    memset(&servaddr, 0, sizeof(servaddr));
    servaddr.sin_family      = AF_INET;
    servaddr.sin_addr.s_addr = INADDR_ANY;
    servaddr.sin_port        = htons(SERVER_PORT_UDP);

    if (bind(sockfd, (struct sockaddr*)&servaddr,
             sizeof(servaddr)) < 0) {
        perror("[UDP] ❌ Erreur bind");
        close(sockfd);
        pthread_exit(NULL);
    }

    printf("[UDP] ✅ En attente de métriques...\n");

    MetricMessage msg;
    struct sockaddr_in client_addr;
    socklen_t client_len = sizeof(client_addr);

    while (1) {
        int n = recvfrom(sockfd, &msg, sizeof(msg), 0,
                        (struct sockaddr*)&client_addr,
                        &client_len);
        if (n < 0) {
            perror("[UDP] Erreur réception");
            continue;
        }

        if (msg.agent_id < 1 ||
            msg.agent_id > MAX_AGENTS) continue;

        int idx = msg.agent_id - 1;

        pthread_mutex_lock(&shared.mutex);

        shared.agents[idx]         = msg;
        shared.agent_connecte[idx] = 1;
        shared.last_update[idx]    = time(NULL);

        // ── Sauvegarder dans l'historique ──────────
        ajouter_historique(msg.agent_id,
                          msg.cpu_percent,
                          msg.mem_percent);

        pthread_mutex_unlock(&shared.mutex);

        printf("[UDP] Agent %d → "
               "CPU:%.1f%% MEM:%.1f%% "
               "TEMP:%.1f°C DISK:%.1f%%\n",
               msg.agent_id,
               msg.cpu_percent,
               msg.mem_percent,
               msg.temperature,
               msg.disk_percent);
    }

    close(sockfd);
    pthread_exit(NULL);
}
