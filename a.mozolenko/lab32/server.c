#define _POSIX_C_SOURCE 200112L
#include <aio.h>
#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>
#include "common.h"
#define MAX_CLIENTS 16
#define AIO_SIGNAL SIGUSR1
struct client {
    int fd;
    struct aiocb request;
    char buffer[SOCKET_BUFFER];
};
static int
submit(struct client *client)
{
    memset(&client->request, 0, sizeof(client->request));
    client->request.aio_fildes = client->fd;
    client->request.aio_buf = client->buffer;
    client->request.aio_nbytes = sizeof(client->buffer);
    client->request.aio_sigevent.sigev_notify = SIGEV_SIGNAL;
    client->request.aio_sigevent.sigev_signo = AIO_SIGNAL;
    if (aio_read(&client->request) == -1) {
        perror("aio_read");
        return -1;
    }
    return 0;
}
static int
completed(struct client *client)
{
    int error = aio_error(&client->request);
    ssize_t bytes;
    size_t i;
    if (error == EINPROGRESS) return 1;
    bytes = aio_return(&client->request);
    if (error != 0 || bytes < 0) {
        if (error > 0) errno = error;
        perror("AIO read completion");
        return 0;
    }
    if (bytes == 0) return 0;
    for (i = 0; i < (size_t)bytes; ++i) {
        client->buffer[i] = (char)toupper((unsigned char)client->buffer[i]);
    }
    if (send_all(STDOUT_FILENO, client->buffer, (size_t)bytes) == -1) {
        perror("stdout");
        return 0;
    }
    return submit(client) == 0;
}
static void
drain(struct client *client)
{
    const struct aiocb *requests[] = { &client->request };
    if (shutdown(client->fd, SHUT_RDWR) == -1 && errno != ENOTCONN) {
        perror("shutdown");
    }
    while (aio_error(&client->request) == EINPROGRESS) {
        if (aio_suspend(requests, 1, NULL) == -1 && errno != EINTR) {
            perror("aio_suspend");
            _Exit(EXIT_FAILURE);
        }
    }
    (void)aio_return(&client->request);
}
int
main(int argc, char *argv[])
{
    static struct client clients[MAX_CLIENTS];
    const struct timespec accept_interval = { 0, 50000000L };
    sigset_t signals;
    int listener;
    int flags;
    int status = EXIT_SUCCESS;
    size_t i;
    if (argc != 2) {
        fprintf(stderr, "Usage: %s socket-path\n", argv[0]);
        return EXIT_FAILURE;
    }
    if (sigemptyset(&signals) == -1 || sigaddset(&signals, AIO_SIGNAL) == -1 ||
        sigaddset(&signals, SIGINT) == -1 || sigaddset(&signals, SIGTERM) == -1 ||
        sigprocmask(SIG_BLOCK, &signals, NULL) == -1 ||
        signal(SIGPIPE, SIG_IGN) == SIG_ERR) {
        perror("signal setup");
        return EXIT_FAILURE;
    }
    for (i = 0; i < MAX_CLIENTS; ++i) clients[i].fd = -1;
    listener = start_server(argv[1], MAX_CLIENTS);
    if (listener == -1) return EXIT_FAILURE;
    flags = fcntl(listener, F_GETFL);
    if (flags == -1 || fcntl(listener, F_SETFL, flags | O_NONBLOCK) == -1) {
        perror("fcntl listener");
        status = EXIT_FAILURE;
        goto cleanup;
    }
    for (;;) {
        int signo;
        for (i = 0; i < MAX_CLIENTS; ++i) {
            if (clients[i].fd != -1 && !completed(&clients[i])) {
                if (close_socket(clients[i].fd) == -1) status = EXIT_FAILURE;
                clients[i].fd = -1;
            }
            if (clients[i].fd == -1) {
                int client = accept(listener, NULL, NULL);
                if (client == -1) {
                    if (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR) {
                        continue;
                    }
                    perror("accept");
                    status = EXIT_FAILURE;
                    goto cleanup;
                }
                flags = fcntl(client, F_GETFL);
                if (flags == -1 || fcntl(client, F_SETFL, flags & ~O_NONBLOCK) == -1) {
                    perror("fcntl client");
                    close_socket(client);
                    continue;
                }
                clients[i].fd = client;
                if (submit(&clients[i]) == -1) {
                    close_socket(client);
                    clients[i].fd = -1;
                }
            }
        }
        signo = sigtimedwait(&signals, NULL, &accept_interval);
        if (signo == SIGINT || signo == SIGTERM) break;
        if (signo == -1 && errno != EAGAIN && errno != EINTR) {
            perror("sigtimedwait");
            status = EXIT_FAILURE;
            break;
        }
    }
cleanup:
    if (close_socket(listener) == -1) status = EXIT_FAILURE;
    if (unlink(argv[1]) == -1) {
        perror("unlink");
        status = EXIT_FAILURE;
    }
    for (i = 0; i < MAX_CLIENTS; ++i) {
        if (clients[i].fd != -1) {
            drain(&clients[i]);
            if (close_socket(clients[i].fd) == -1) status = EXIT_FAILURE;
        }
    }
    return status;
}
