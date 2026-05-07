#include "serveur.h"
#include "shared_data.h"
#include "thread_udp.h"
#include "thread_tcp.h"
#include "thread_dashboard.h"
#include "thread_web.h"
#include "thread_watchdog.h"    // ← AJOUTER

void handle_signal(int sig __attribute__((unused))) {
    printf("\n\n[SERVEUR] Arrêt propre...\n");
    shared_data_destroy();
    exit(0);
}

int main() {
    signal(SIGINT, handle_signal);

    printf("╔══════════════════════════════════════════╗\n");
    printf("║      MINI MONITOR — SERVEUR CENTRAL      ║\n");
    printf("║  UDP:%-5d TCP:%-5d WEB:%-5d         ║\n",
           SERVER_PORT_UDP, SERVER_PORT_TCP, PORT_WEB);
    printf("╚══════════════════════════════════════════╝\n\n");

    shared_data_init();

    pthread_t tid_udp, tid_tcp, tid_dashboard;
    pthread_t tid_web, tid_watchdog;    // ← AJOUTER

    pthread_create(&tid_udp, NULL,
                   thread_udp_func, NULL);
    pthread_create(&tid_tcp, NULL,
                   thread_tcp_func, NULL);
    pthread_create(&tid_dashboard, NULL,
                   thread_dashboard_func, NULL);
    pthread_create(&tid_web, NULL,
                   thread_web_func, NULL);
    pthread_create(&tid_watchdog, NULL,
                   thread_watchdog_func, NULL);  // ← AJOUTER

    printf("[SERVEUR] ✅ 5 threads créés et actifs\n");
    printf("[SERVEUR] ✅ Dashboard → "
           "http://localhost:%d\n\n", PORT_WEB);

    pthread_join(tid_udp, NULL);
    pthread_join(tid_tcp, NULL);
    pthread_join(tid_dashboard, NULL);
    pthread_join(tid_web, NULL);
    pthread_join(tid_watchdog, NULL);   // ← AJOUTER

    return 0;
}
