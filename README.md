# Mini Monitor

Système de supervision distribué écrit en **C** (sockets + threads POSIX).
Des agents envoient leurs métriques système à un **serveur central**, qui les centralise, détecte les situations critiques et les affiche en temps réel dans le terminal et dans un **dashboard web**.

---

## Fonctionnalités

- **Collecte des métriques** de jusqu'à 3 agents : CPU, mémoire, température, réseau, disque, nombre de processus
- **Double canal réseau** :
  - **UDP** pour les métriques normales (léger, envoi en continu)
  - **TCP** pour les alertes critiques (fiable, aucune perte)
- **Détection d'alertes** à partir de seuils configurables
- **Watchdog** : un agent qui n'envoie plus rien depuis plus de 10 s est signalé comme déconnecté
- **Dashboard terminal** avec couleurs ANSI et barres de progression
- **Dashboard web** sur `http://localhost:8082` avec historique CPU sur 30 secondes et une API JSON (`/data`)
- **Synchronisation** des données partagées entre threads par mutex et variable de condition

---

## Architecture

```
   Agent 1 ─┐                     ┌──────────── SERVEUR CENTRAL ────────────┐
   Agent 2 ─┼── UDP :8080 ──────► │ thread_udp       → métriques            │
   Agent 3 ─┘── TCP :8081 ──────► │ thread_tcp       → alertes critiques    │
                                  │ thread_watchdog  → détection timeout    │
                                  │ thread_dashboard → affichage terminal   │
   Navigateur ◄── HTTP :8082 ──── │ thread_web       → dashboard + /data    │
                                  │            ▲                            │
                                  │      SharedData (mutex + cond)          │
                                  └─────────────────────────────────────────┘
```

Le serveur lance **5 threads** qui accèdent à une structure partagée `SharedData` (métriques courantes, historique, liste des alertes).

### Format des messages

Les agents et le serveur échangent tous la même structure, définie dans `message.h` :

```c
typedef struct {
    int   agent_id;      // 1, 2 ou 3
    float cpu_percent;
    float mem_percent;
    float temperature;
    float network_kbps;
    float disk_percent;
    int   process_count;
    int   is_critical;   // 1 = alerte critique, 0 = normal
} MetricMessage;
```

---

## Structure du projet

```
serveur/
├── main.c               # Point d'entrée, création des 5 threads
├── serveur.h            # Constantes, seuils, structure SharedData
├── message.h            # Structure MetricMessage + ports (partagé)
├── shared_data.c/.h     # Init des données partagées, alertes, historique
├── thread_udp.c/.h      # Réception des métriques (UDP 8080)
├── thread_tcp.c/.h      # Réception des alertes critiques (TCP 8081)
├── thread_watchdog.c/.h # Détection des agents inactifs
├── thread_dashboard.c/.h# Affichage terminal temps réel
├── thread_web.c/.h      # Serveur HTTP + dashboard web (8082)
├── test_agent.c         # Agent simulé pour tester le serveur
└── Makefile
```

---

## Prérequis

- Linux (testé sur Ubuntu)
- `gcc` et `make`
- Bibliothèque `pthread`

---

## Compilation et exécution

### Serveur

```bash
cd serveur
make          # compile → ./serveur
make run      # compile et lance
make clean    # supprime l'exécutable
```

Pour arrêter proprement le serveur : `Ctrl + C`.

### Agent de test

Dans un second terminal :

```bash
cd serveur
gcc -Wall test_agent.c -o test_agent
./test_agent
```

L'agent simulé joue un scénario en 4 phases :
1. Métriques normales
2. CPU critique (95 %), avec une alerte envoyée en TCP
3. Température critique (92 °C), avec une alerte envoyée en TCP
4. Retour à la normale

### Dashboard web

Ouvrir **http://localhost:8082** dans un navigateur.
Les données brutes au format JSON sont disponibles sur **http://localhost:8082/data**.

---

## Seuils d'alerte

| Métrique   | Seuil   |
|------------|---------|
| CPU        | 90 %    |
| Mémoire    | 85 %    |
| Température| 85 °C   |
| Disque     | 90 %    |
| Processus  | 300     |
| Timeout agent | 10 s |

Ils se modifient dans `serveur.h` (et `thread_watchdog.h` pour le timeout).

---

## Ports

| Port | Protocole | Rôle               |
|------|-----------|--------------------|
| 8080 | UDP       | Métriques normales |
| 8081 | TCP       | Alertes critiques  |
| 8082 | HTTP      | Dashboard web      |

---

## Concepts mis en œuvre

- Programmation réseau : sockets UDP et TCP
- Multithreading avec `pthread`
- Synchronisation : `pthread_mutex_t`, `pthread_cond_t`
- Serveur HTTP minimal écrit à la main
- Gestion des signaux (`SIGINT`) pour un arrêt propre
