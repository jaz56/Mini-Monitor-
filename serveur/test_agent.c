#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include "message.h"

#define SERVER_IP "127.0.0.1"

// Envoyer métrique UDP
void envoyer_udp(int sock, struct sockaddr_in* addr,
                 MetricMessage* msg) {
    sendto(sock, msg, sizeof(*msg), 0,
           (struct sockaddr*)addr, sizeof(*addr));
    printf("[TEST] UDP envoyé → CPU:%.1f%% MEM:%.1f%%"
           " TEMP:%.1f°C\n",
           msg->cpu_percent,
           msg->mem_percent,
           msg->temperature);
}

// Envoyer alerte TCP
void envoyer_alerte_tcp(MetricMessage* msg) {
    int sock_tcp = socket(AF_INET, SOCK_STREAM, 0);

    struct sockaddr_in servaddr;
    memset(&servaddr, 0, sizeof(servaddr));
    servaddr.sin_family      = AF_INET;
    servaddr.sin_addr.s_addr = inet_addr(SERVER_IP);
    servaddr.sin_port        = htons(SERVER_PORT_TCP);

    if (connect(sock_tcp, (struct sockaddr*)&servaddr,
                sizeof(servaddr)) == 0) {
        send(sock_tcp, msg, sizeof(*msg), 0);
        printf("[TEST] 🚨 Alerte TCP envoyée !\n");
    } else {
        perror("[TEST] Erreur connexion TCP");
    }
    close(sock_tcp);
}

int main() {
    printf("=== TEST AGENT SIMULÉ ===\n\n");

    // Socket UDP
    int sock_udp = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in servaddr;
    memset(&servaddr, 0, sizeof(servaddr));
    servaddr.sin_family      = AF_INET;
    servaddr.sin_addr.s_addr = inet_addr(SERVER_IP);
    servaddr.sin_port        = htons(SERVER_PORT_UDP);

    MetricMessage msg;
    memset(&msg, 0, sizeof(msg));
    msg.agent_id      = 1;
    msg.cpu_percent   = 30.0;
    msg.mem_percent   = 50.0;
    msg.temperature   = 45.0;
    msg.network_kbps  = 100.0;
    msg.disk_percent  = 35.0;
    msg.process_count = 100;
    msg.is_critical   = 0;

    printf("--- Phase 1 : Métriques normales ---\n");
    for (int i = 0; i < 5; i++) {
        envoyer_udp(sock_udp, &servaddr, &msg);
        sleep(2);
    }

    printf("\n--- Phase 2 : Montée CPU critique ---\n");
    msg.cpu_percent = 95.0;
    msg.is_critical = 1;

    // Envoyer UDP + Alerte TCP
    envoyer_udp(sock_udp, &servaddr, &msg);
    envoyer_alerte_tcp(&msg);
    sleep(2);

    printf("\n--- Phase 3 : Température critique ---\n");
    msg.cpu_percent  = 60.0;
    msg.temperature  = 92.0;
    msg.is_critical  = 1;

    envoyer_udp(sock_udp, &servaddr, &msg);
    envoyer_alerte_tcp(&msg);
    sleep(2);

    printf("\n--- Phase 4 : Retour à la normale ---\n");
    msg.cpu_percent  = 25.0;
    msg.temperature  = 45.0;
    msg.is_critical  = 0;

    for (int i = 0; i < 3; i++) {
        envoyer_udp(sock_udp, &servaddr, &msg);
        sleep(2);
    }

    printf("\n✅ Test terminé !\n");
    close(sock_udp);
    return 0;
}
