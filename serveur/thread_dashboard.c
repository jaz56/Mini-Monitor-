#include "thread_dashboard.h"

// Codes couleurs ANSI
#define VERT    "\033[32m"
#define ROUGE   "\033[31m"
#define JAUNE   "\033[33m"
#define CYAN    "\033[36m"
#define RESET   "\033[0m"
#define BOLD    "\033[1m"

// ── Effacer l'écran correctement ──────────────────
void clear_screen() {
    // Méthode la plus robuste pour Ubuntu
    system("clear");
    fflush(stdout);
}
// ── Afficher une barre de progression ─────────────
void print_barre(float val, float max) {
    int filled = (int)((val / max) * 20);
    if (filled > 20) filled = 20;
    printf("[");
    for (int i = 0; i < 20; i++) {
        if (i < filled) {
            if (val / max > 0.85)
                printf("%s█%s", ROUGE, RESET);
            else if (val / max > 0.60)
                printf("%s█%s", JAUNE, RESET);
            else
                printf("%s█%s", VERT, RESET);
        } else {
            printf("░");
        }
    }
    printf("]");
}

// ── Afficher valeur avec couleur ──────────────────
void print_val(float val, float seuil, const char* unit) {
    if (val <= 0.0) {
        printf("%s%-10s%s", JAUNE, "N/A", RESET);
    } else if (val >= seuil) {
        printf("%s%6.1f %-3s ⚠️%s ", ROUGE, val, unit, RESET);
    } else {
        printf("%s%6.1f %-3s   %s ", VERT, val, unit, RESET);
    }
}

void print_int_val(int val, int seuil) {
    if (val <= 0) {
        printf("%s%-10s%s", JAUNE, "N/A", RESET);
    } else if (val >= seuil) {
        printf("%s%6d ⚠️%s    ", ROUGE, val, RESET);
    } else {
        printf("%s%6d%s      ", VERT, val, RESET);
    }
}

// ── Afficher statut connexion agent ───────────────
void print_statut(int connecte, time_t last_update) {
    if (!connecte) {
        printf("%s● HORS LIGNE%s", ROUGE, RESET);
        return;
    }
    time_t now = time(NULL);
    if (now - last_update > 10) {
        printf("%s● INACTIF  %s", JAUNE, RESET);
    } else {
        printf("%s● EN LIGNE %s", VERT, RESET);
    }
}

// ── Thread principal dashboard ────────────────────
void* thread_dashboard_func(void* arg) {
    printf("[DASHBOARD] ✅ Thread démarré\n");
    sleep(2);

    while (1) {
        // Lire données (mutex court)
        pthread_mutex_lock(&shared.mutex);

        MetricMessage agents_copy[MAX_AGENTS];
        int           connectes[MAX_AGENTS];
        time_t        last_update_copy[MAX_AGENTS];
        Alerte        alertes_copy[MAX_ALERTES];
        int           nb_alertes = shared.nb_alertes;

        memcpy(agents_copy,      shared.agents,
               sizeof(agents_copy));
        memcpy(connectes,        shared.agent_connecte,
               sizeof(connectes));
        memcpy(last_update_copy, shared.last_update,
               sizeof(last_update_copy));
        memcpy(alertes_copy,     shared.alertes,
               nb_alertes * sizeof(Alerte));

        pthread_mutex_unlock(&shared.mutex);

        // ── Affichage ──────────────────────────────
        clear_screen();

        char ts[32];
        get_timestamp(ts);

        // En-tête
        printf("%s╔══════════════════════════════════════════════════════════════╗%s\n", BOLD, RESET);
        printf("%s║      🖥️  MINI MONITOR — SURVEILLANCE RESEAU TEMPS REEL      ║%s\n", BOLD, RESET);
        printf("%s║                      Heure : %-8s                       ║%s\n", BOLD, ts, RESET);
        printf("%s╠══════════════════════════════════════════════════════════════╣%s\n", BOLD, RESET);

        // Statut des agents
        printf("║  %-8s  │  %-11s  │  %-10s                    ║\n",
               "AGENT", "STATUT", "DERNIERE MAJ");
        printf("╠══════════════════════════════════════════════════════════════╣\n");

        for (int i = 0; i < MAX_AGENTS; i++) {
            printf("║  Agent %d    │  ", i + 1);
            print_statut(connectes[i], last_update_copy[i]);

            if (connectes[i]) {
                char ts_agent[32];
                struct tm* t = localtime(&last_update_copy[i]);
                strftime(ts_agent, 32, "%H:%M:%S", t);
                printf("  │  %s%-8s%s", CYAN, ts_agent, RESET);
            } else {
                printf("  │  %s%-8s%s", JAUNE, "---", RESET);
            }
            printf("                    ║\n");
        }

        // Métriques CPU et Mémoire
        printf("╠══════════════════════════════════════════════════════════════╣\n");
        printf("║  %-8s  │  %-25s  │  %-20s  ║\n",
               "AGENT", "CPU %", "MEMOIRE %");
        printf("╠══════════════════════════════════════════════════════════════╣\n");

        for (int i = 0; i < MAX_AGENTS; i++) {
            if (!connectes[i]) continue;
            printf("║  Agent %d    │  ", i + 1);
            print_val(agents_copy[i].cpu_percent, SEUIL_CPU, "%");
            print_barre(agents_copy[i].cpu_percent, 100);
            printf("  │  ");
            print_val(agents_copy[i].mem_percent, SEUIL_MEM, "%");
            printf("  ║\n");
        }

        // Métriques Température et Disque
        printf("╠══════════════════════════════════════════════════════════════╣\n");
        printf("║  %-8s  │  %-25s  │  %-20s  ║\n",
               "AGENT", "TEMPERATURE °C", "DISQUE %");
        printf("╠══════════════════════════════════════════════════════════════╣\n");

        for (int i = 0; i < MAX_AGENTS; i++) {
            if (!connectes[i]) continue;
            printf("║  Agent %d    │  ", i + 1);
            print_val(agents_copy[i].temperature, SEUIL_TEMP, "°C");
            printf("                    │  ");
            print_val(agents_copy[i].disk_percent, SEUIL_DISQUE, "%");
            printf("  ║\n");
        }

        // Métriques Réseau et Processus
        printf("╠══════════════════════════════════════════════════════════════╣\n");
        printf("║  %-8s  │  %-25s  │  %-20s  ║\n",
               "AGENT", "RESEAU KB/s", "PROCESSUS");
        printf("╠══════════════════════════════════════════════════════════════╣\n");

        for (int i = 0; i < MAX_AGENTS; i++) {
            if (!connectes[i]) continue;
            printf("║  Agent %d    │  ", i + 1);
            print_val(agents_copy[i].network_kbps, 1000, "KB/s");
            printf("                    │  ");
            print_int_val(agents_copy[i].process_count, SEUIL_PROCESS);
            printf("  ║\n");
        }

        // Section alertes
        printf("╠══════════════════════════════════════════════════════════════╣\n");

        if (nb_alertes == 0) {
            printf("║  %s✅ Aucune alerte — Systeme nominal%s"
                   "                           ║\n",
                   VERT, RESET);
        } else {
            printf("║  %s🚨 ALERTES CRITIQUES : %-3d%s"
                   "                                  ║\n",
                   ROUGE, nb_alertes, RESET);
            printf("╠══════════════════════════════════════════════════════════════╣\n");

            // 5 dernières alertes
            int start = nb_alertes > 5 ? nb_alertes - 5 : 0;
            for (int i = start; i < nb_alertes; i++) {
                printf("║  %s[%s]%s Agent %d → %s%-35s%s ║\n",
                       CYAN,
                       alertes_copy[i].timestamp,
                       RESET,
                       alertes_copy[i].agent_id,
                       ROUGE,
                       alertes_copy[i].message,
                       RESET);
            }
        }

        printf("╚══════════════════════════════════════════════════════════════╝\n");
        printf("  %s[Ctrl+C pour arreter]%s\n", JAUNE, RESET);

        fflush(stdout);
        sleep(REFRESH_RATE);
    }

    pthread_exit(NULL);
}
// ── Ajouter dans thread_dashboard.c ──────────────
// Attendre une nouvelle alerte (avec timeout)
void attendre_alerte() {
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    ts.tv_sec += 5;  // timeout 5 secondes

    pthread_mutex_lock(&shared.mutex);

    while (!shared.nouvelle_alerte) {
        // 🔑 pthread_cond_wait → libère mutex et attend
        int ret = pthread_cond_timedwait(
                      &shared.cond_alerte,
                      &shared.mutex,
                      &ts);
        if (ret != 0) break;  // timeout
    }

    shared.nouvelle_alerte = 0;  // reset flag
    pthread_mutex_unlock(&shared.mutex);
}
