CC      = gcc
CFLAGS  = -Wall -Wextra -pthread

SRC_DIR = src
CLIENT  = $(SRC_DIR)/client/client
SERVER  = $(SRC_DIR)/server/server

CLIENT_SRC = $(SRC_DIR)/client/client.c
SERVER_SRC = $(SRC_DIR)/server/server.c

PORT = 1234
IP   = 127.0.0.1

all: $(CLIENT) $(SERVER)

$(SERVER): $(SERVER_SRC)
	$(CC) $(CFLAGS) -o $@ $^

$(CLIENT): $(CLIENT_SRC)
	$(CC) $(CFLAGS) -o $@ $^

run-server: all
	./$(SERVER) $(PORT)

run-client: all
	./$(CLIENT) $(IP) $(PORT)

clean:
	rm -f $(CLIENT) $(SERVER)

re: clean all

.PHONY: all clean re run-server run-client

