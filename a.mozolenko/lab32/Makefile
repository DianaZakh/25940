CC=gcc
CFLAGS=-std=c99 -Wall -Wextra -pedantic
TARGETS=server client
LDLIBS=-lsocket -lnsl -lrt

all: $(TARGETS)

server: server.c common.c common.h
	$(CC) $(CFLAGS) -o server server.c common.c $(LDLIBS)

client: client.c common.c common.h
	$(CC) $(CFLAGS) -o client client.c common.c $(LDLIBS)

clean:
	rm -f $(TARGETS) *.o
