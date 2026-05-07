#include "shared_data.h"

// Définition variable globale
SharedData shared;

void shared_data_init() {
    memset(&shared, 0, sizeof(SharedData));

    pthread_mutex_init(&shared.mutex, NULL);
    pthread_cond_init(&shared.cond_alerte, NULL);

    shared.nb_alertes      = 0;
    shared.nouvelle_alerte = 0;

    for (int i = 0; i < MAX_AGENTS; i++) {
        shared.agent_connecte[i] = 0;
        shared.hist_index[i]     = 0;
        // Initialiser historique à 0
        memset(shared.historique_cpu[i], 0,
               sizeof(shared.historique_cpu[i]));
        memset(shared.historique_mem[i], 0,
               sizeof(shared.historique_mem[i]));
    }

    printf("[SERVEUR] ✅ Données partagées initialisées\n");
}

void shared_data_destroy() {
    pthread_mutex_destroy(&shared.mutex);
    pthread_cond_destroy(&shared.cond_alerte);
    printf("[SERVEUR] ✅ Ressources libérées\n");
}

void get_timestamp(char* buffer) {
    time_t now = time(NULL);
    struct tm* t = localtime(&now);
    strftime(buffer, 32, "%H:%M:%S", t);
}

void ajouter_alerte(int agent_id, const char* message) {
    pthread_mutex_lock(&shared.mutex);

    if (shared.nb_alertes < MAX_ALERTES) {
        Alerte* a = &shared.alertes[shared.nb_alertes];
        a->agent_id = agent_id;
        strncpy(a->message, message, 255);
        a->message[255] = '\0';
        get_timestamp(a->timestamp);
        shared.nb_alertes++;

        shared.nouvelle_alerte = 1;
        pthread_cond_signal(&shared.cond_alerte);

        printf("[ALERTE] 🚨 Agent %d : %s\n",
               agent_id, message);
    }

    pthread_mutex_unlock(&shared.mutex);
}

// Ajouter un point à l'historique CPU/MEM
void ajouter_historique(int agent_id,
                        float cpu, float mem) {
    if (agent_id < 1 || agent_id > MAX_AGENTS) return;

    int idx = agent_id - 1;

    // Pas besoin de mutex ici car appelé depuis
    // thread_udp qui a déjà le mutex
    int pos = shared.hist_index[idx];
    shared.historique_cpu[idx][pos] = cpu;
    shared.historique_mem[idx][pos] = mem;

    // Avancer l'index circulaire
    shared.hist_index[idx] =
        (pos + 1) % MAX_HISTORIQUE;
}
