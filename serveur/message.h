#ifndef MESSAGE_H
#define MESSAGE_H

// ================================================
// message.h — PARTAGE PAR TOUS LES MEMBRES
// Ne pas modifier sans accord de toute l'equipe !
// ================================================

#define SERVER_PORT_UDP  8080   // métriques normales
#define SERVER_PORT_TCP  8081   // alertes critiques

typedef struct {
    int   agent_id;      // 1, 2 ou 3
    float cpu_percent;   // Membre 1
    float mem_percent;   // Membre 1
    float temperature;   // Membre 2
    float network_kbps;  // Membre 2
    float disk_percent;  // Membre 3
    int   process_count; // Membre 3
    int   is_critical;   // 1 = alerte critique, 0 = normal
} MetricMessage;

#endif
