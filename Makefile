CC     = gcc
CFLAGS = -Wall -Wextra -pthread

all: agent

agent: agent_complet.c metrics_cpu.c metrics_mem.c metrics_temp.c metrics_network.c metrics_disk.c metrics_process.c message.h
	$(CC) $(CFLAGS) -o agent agent_complet.c metrics_cpu.c metrics_mem.c metrics_temp.c metrics_network.c metrics_disk.c metrics_process.c

clean:
	rm -f agent
