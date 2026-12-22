#define _POSIX_C_SOURCE 200112L
#include <errno.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <unistd.h>
#include "common.h"
#define MAX_CLIENTS 32
static volatile sig_atomic_t stop;
static void
stop_server(int signo)
{
    (void)signo;
    stop = 1;
}
int
main(int argc, char *argv[])
{
    struct sigaction action = { 0 };
    struct pollfd fds[MAX_CLIENTS + 1];
    int listener;
    nfds_t count = 1;
    int status = EXIT_SUCCESS;
    if (argc != 2) {
        fprintf(stderr, "Usage: %s socket-path\n", argv[0]);
        return EXIT_FAILURE;
    }
    action.sa_handler = stop_server;
    if (sigemptyset(&action.sa_mask) == -1 ||
        sigaction(SIGTERM, &action, NULL) == -1 ||
        sigaction(SIGINT, &action, NULL) == -1 ||
        signal(SIGPIPE, SIG_IGN) == SIG_ERR) {
        perror("signal setup");
        return EXIT_FAILURE;
    }
    listener = start_server(argv[1], MAX_CLIENTS);
    if (listener == -1) return EXIT_FAILURE;
    fds[0].fd = listener;
    fds[0].events = POLLIN;
    while (!stop) {
        nfds_t i = 1;
        if (poll(fds, count, 250) == -1) {
            if (errno == EINTR) continue;
            perror("poll");
            status = EXIT_FAILURE;
            break;
        }
        while (i < count) {
            int result = 1;
            if ((fds[i].revents & (POLLIN | POLLHUP)) != 0) {
                result = uppercase_chunk(fds[i].fd, STDOUT_FILENO);
                if (result == -1) perror("client I/O");
            } else if ((fds[i].revents & (POLLERR | POLLNVAL)) != 0) {
                result = 0;
            }
            if (result <= 0) {
                if (close_socket(fds[i].fd) == -1) status = EXIT_FAILURE;
                fds[i] = fds[--count];
            } else {
                ++i;
            }
        }
        if ((fds[0].revents & POLLIN) != 0 && !stop) {
            int client = accept(listener, NULL, NULL);
            if (client == -1) {
                if (errno != EINTR) perror("accept");
            } else if (count == MAX_CLIENTS + 1) {
                if (close_socket(client) == -1) status = EXIT_FAILURE;
            } else {
                fds[count].fd = client;
                fds[count++].events = POLLIN;
            }
        }
    }
    while (count != 0) {
        if (close_socket(fds[--count].fd) == -1) status = EXIT_FAILURE;
    }
    if (unlink(argv[1]) == -1) {
        perror("unlink");
        status = EXIT_FAILURE;
    }
    return status;
}
