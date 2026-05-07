#ifndef SHARED_DATA_H
#define SHARED_DATA_H

#include "serveur.h"

#define MAX_HISTORIQUE 30  // 30 points = 30 secondes

// Initialisation et destruction
void shared_data_init();
void shared_data_destroy();

// Utilitaires
void ajouter_alerte(int agent_id, const char* message);
void ajouter_historique(int agent_id, float cpu, float mem);
void get_timestamp(char* buffer);

#endif
