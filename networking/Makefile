# Compiler and flags
CC = gcc
CFLAGS = -g -Wall -Wextra
# Libraries needed for the server (OpenSSL for MD5)
SERVER_LIBS = -lssl -lcrypto

# Target executables
TARGETS = client server

# Default target: build all executables
all: $(TARGETS)

# Rule to build the client executable
# It depends on client.c and sham.h
client: client.c sham.h
	$(CC) $(CFLAGS) -o client client.c

# Rule to build the server executable
# It now links with the OpenSSL crypto libraries
server: server.c sham.h
	$(CC) $(CFLAGS) -o server server.c $(SERVER_LIBS)

# Rule to clean up all build files
clean:
	rm -f $(TARGETS)

# Phony targets to prevent conflicts with files named 'all' or 'clean'
.PHONY: all clean

