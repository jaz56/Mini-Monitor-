#include "thread_tcp.h"

void* thread_tcp_func(void* arg) {
    printf("[TCP] ✅ Thread démarré — port %d\n", SERVER_PORT_TCP);

    int sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) {
        perror("[TCP] ❌ Erreur socket");
        pthread_exit(NULL);
    }

    // Réutiliser le port rapidement
    int opt = 1;
    setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in servaddr;
    memset(&servaddr, 0, sizeof(servaddr));
    servaddr.sin_family      = AF_INET;
    servaddr.sin_addr.s_addr = INADDR_ANY;
    servaddr.sin_port        = htons(SERVER_PORT_TCP);

    if (bind(sockfd, (struct sockaddr*)&servaddr,
             sizeof(servaddr)) < 0) {
        perror("[TCP] ❌ Erreur bind");
        close(sockfd);
        pthread_exit(NULL);
    }

    listen(sockfd, 10);
    printf("[TCP] ✅ En attente d'alertes critiques...\n");

    while (1) {
        struct sockaddr_in client_addr;
        socklen_t client_len = sizeof(client_addr);

        int client_fd = accept(sockfd,
                              (struct sockaddr*)&client_addr,
                              &client_len);
        if (client_fd < 0) {
            perror("[TCP] Erreur accept");
            continue;
        }

        MetricMessage msg;
        int n = recv(client_fd, &msg, sizeof(msg), 0);

        if (n > 0 && msg.agent_id >= 1
                  && msg.agent_id <= MAX_AGENTS) {
            char alerte_msg[256];

            // Identifier le type d'alerte
            if (msg.cpu_percent >= SEUIL_CPU)
                snprintf(alerte_msg, 256,
                    "CPU CRITIQUE: %.1f%%", msg.cpu_percent);
            else if (msg.mem_percent >= SEUIL_MEM)
                snprintf(alerte_msg, 256,
                    "MEMOIRE CRITIQUE: %.1f%%", msg.mem_percent);
            else if (msg.temperature >= SEUIL_TEMP)
                snprintf(alerte_msg, 256,
                    "TEMPERATURE CRITIQUE: %.1f C", msg.temperature);
            else if (msg.disk_percent >= SEUIL_DISQUE)
                snprintf(alerte_msg, 256,
                    "DISQUE CRITIQUE: %.1f%%", msg.disk_percent);
            else if (msg.process_count >= SEUIL_PROCESS)
                snprintf(alerte_msg, 256,
                    "PROCESSUS CRITIQUE: %d", msg.process_count);
            else
                snprintf(alerte_msg, 256,
                    "ALERTE GENERIQUE Agent %d", msg.agent_id);

            ajouter_alerte(msg.agent_id, alerte_msg);
        }

        close(client_fd);
    }

    close(sockfd);
    pthread_exit(NULL);
}
