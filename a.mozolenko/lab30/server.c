#define _POSIX_C_SOURCE 200112L
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <unistd.h>
#include "common.h"
int
main(int argc, char *argv[])
{
    int listener;
    int client;
    int status = EXIT_FAILURE;
    if (argc != 2) {
        fprintf(stderr, "Usage: %s socket-path\n", argv[0]);
        return EXIT_FAILURE;
    }
    if (signal(SIGPIPE, SIG_IGN) == SIG_ERR) {
        perror("signal");
        return EXIT_FAILURE;
    }
    listener = start_server(argv[1], 1);
    if (listener == -1) return EXIT_FAILURE;
    do {
        client = accept(listener, NULL, NULL);
    } while (client == -1 && errno == EINTR);
    if (client == -1) {
        perror("accept");
    } else {
        if (uppercase_write(client, STDOUT_FILENO) == -1) {
            perror("socket I/O");
        } else {
            status = EXIT_SUCCESS;
        }
        if (close_socket(client) == -1) status = EXIT_FAILURE;
    }
    if (close_socket(listener) == -1) status = EXIT_FAILURE;
    if (unlink(argv[1]) == -1) {
        perror("unlink");
        status = EXIT_FAILURE;
    }
    return status;
}
