CC     = gcc
FLAGS  = -Wall -Wextra -pthread
TARGET = serveur

SOURCES = main.c              \
          shared_data.c       \
          thread_udp.c        \
          thread_tcp.c        \
          thread_dashboard.c  \
          thread_web.c        \
          thread_watchdog.c

all:
	$(CC) $(FLAGS) $(SOURCES) -o $(TARGET)
	@echo "✅ Compilation réussie → ./$(TARGET)"

clean:
	rm -f $(TARGET)
	@echo "🧹 Nettoyé"

run: all
	./$(TARGET)
