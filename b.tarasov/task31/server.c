#define _POSIX_C_SOURCE 200809L

#include <ctype.h>
#include <errno.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

enum { MAX_CLIENTS = 16 };
static const char *socket_path;

static void cleanup(void)
{
    unlink(socket_path);
}

static void stop(int sig)
{
    unlink(socket_path);
    _exit(128 + sig);
}

/* 1 = data, 0 = EOF, -1 = error. */
static int read_client(int fd)
{
    char buf[4096];
    ssize_t n, i;

    do {
        n = read(fd, buf, sizeof buf);
    } while (n == -1 && errno == EINTR);

    if (n == -1)
        perror("read client");
    if (n <= 0)
        return (int)n;

    for (i = 0; i < n; ++i)
        buf[i] = (char)toupper((unsigned char)buf[i]);

    if (fwrite(buf, 1, (size_t)n, stdout) != (size_t)n ||
        fflush(stdout) == EOF) {
        perror("stdout");
        exit(1);
    }
    return 1;
}

static int serve(int listener)
{
    struct pollfd fds[MAX_CLIENTS + 1];
    int i;

    fds[0].fd = listener;
    fds[0].events = POLLIN;
    for (i = 1; i <= MAX_CLIENTS; ++i) {
        fds[i].fd = -1;
        fds[i].events = POLLIN;
    }

    for (;;) {
        if (poll(fds, MAX_CLIENTS + 1, -1) == -1) {
            if (errno == EINTR)
                continue;
            perror("poll");
            return 1;
        }

        for (i = 1; i <= MAX_CLIENTS; ++i) {
            if (fds[i].fd != -1 && fds[i].revents != 0 &&
                read_client(fds[i].fd) <= 0) {
                close(fds[i].fd);
                fds[i].fd = -1;
            }
        }

        if (fds[0].revents & POLLIN) {
            int fd = accept(listener, NULL, NULL);

            if (fd == -1) {
                if (errno == EINTR)
                    continue;
                perror("accept");
                return 1;
            }

            for (i = 1; i <= MAX_CLIENTS && fds[i].fd != -1; ++i) {}
            if (i <= MAX_CLIENTS)
                fds[i].fd = fd;
            else
                close(fd);
        } else if (fds[0].revents != 0) {
            fputs("Listener error\n", stderr);
            return 1;
        }
    }
}

int main(int argc, char *argv[])
{
    struct sockaddr_un addr;
    int listener, status;

    if (argc != 2 || strlen(argv[1]) >= sizeof addr.sun_path) {
        fprintf(stderr, "Usage: %s socket-path\n", argv[0]);
        return 2;
    }

    memset(&addr, 0, sizeof addr);
    addr.sun_family = AF_UNIX;
    strcpy(addr.sun_path, argv[1]);

    listener = socket(AF_UNIX, SOCK_STREAM, 0);
    if (listener == -1) {
        perror("socket");
        return 1;
    }
    if (bind(listener, (struct sockaddr *)&addr, sizeof addr) == -1) {
        perror("bind");
        close(listener);
        return 1;
    }

    socket_path = argv[1];
    if (atexit(cleanup) != 0) {
        cleanup();
        close(listener);
        return 1;
    }
    if (signal(SIGINT, stop) == SIG_ERR ||
        signal(SIGTERM, stop) == SIG_ERR ||
        signal(SIGPIPE, SIG_IGN) == SIG_ERR) {
        perror("signal");
        close(listener);
        return 1;
    }
    if (listen(listener, MAX_CLIENTS) == -1) {
        perror("listen");
        close(listener);
        return 1;
    }

    status = serve(listener);
    close(listener);
    return status;
}
