#include "thread_watchdog.h"

void* thread_watchdog_func(void* arg) {
    printf("[WATCHDOG] ✅ Thread démarré\n");

    while (1) {
        sleep(3);  // Vérifier toutes les 3 secondes

        time_t now = time(NULL);

        pthread_mutex_lock(&shared.mutex);

        for (int i = 0; i < MAX_AGENTS; i++) {
            if (!shared.agent_connecte[i]) continue;

            int secondes = (int)(now -
                           shared.last_update[i]);

            // Agent inactif depuis trop longtemps
            if (secondes > TIMEOUT_AGENT) {
                printf("[WATCHDOG] ⚠️  Agent %d "
                       "inactif depuis %ds\n",
                       i + 1, secondes);

                // Créer alerte de déconnexion
                char msg[256];
                snprintf(msg, 256,
                    "AGENT %d DECONNECTE "
                    "(inactif %ds)",
                    i + 1, secondes);

                // Ajouter alerte sans re-locker
                if (shared.nb_alertes < MAX_ALERTES) {
                    Alerte* a = &shared.alertes[
                                shared.nb_alertes];
                    a->agent_id = i + 1;
                    strncpy(a->message, msg, 255);
                    get_timestamp(a->timestamp);
                    shared.nb_alertes++;
                    shared.nouvelle_alerte = 1;
                    pthread_cond_signal(
                        &shared.cond_alerte);
                }
            }
        }

        pthread_mutex_unlock(&shared.mutex);
    }

    pthread_exit(NULL);
}
