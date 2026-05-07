#ifndef MESSAGE_H
#define MESSAGE_H

typedef struct {
    int   agent_id;
    float cpu_percent;
    float mem_percent;
    float temperature;
    float network_kbps;
    float disk_percent;
    int   process_count;
    int   is_critical;
} MetricMessage;

typedef struct {
    float cpu_percent;
    float mem_percent;
    float temperature;
    float network_kbps;
    float disk_percent;
    int   process_count;
} AgentState;

#define SERVER_IP               "192.168.1.2"
#define UDP_PORT                8080
#define TCP_PORT                8081
#define THRESHOLD_CPU           90.0f
#define THRESHOLD_MEM           90.0f
#define THRESHOLD_TEMP          85.0f
#define THRESHOLD_DISK          90.0f
#define THRESHOLD_PROCESS_COUNT 300
#define SEND_INTERVAL           2
#define RECONNECT_DELAY         3

#endif
