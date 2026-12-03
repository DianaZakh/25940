#define _POSIX_C_SOURCE 200809L

#include <aio.h>
#include <ctype.h>
#include <errno.h>
#include <pthread.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

enum { MAX_CLIENTS = 16, BUF_SIZE = 4096 };

struct client {
    int fd;
    struct aiocb request;
    char buf[BUF_SIZE];
};

static struct client clients[MAX_CLIENTS];
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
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

static void print_upper(char *buf, size_t n)
{
    size_t i;

    for (i = 0; i < n; ++i)
        buf[i] = (char)toupper((unsigned char)buf[i]);

    if (fwrite(buf, 1, n, stdout) != n || fflush(stdout) == EOF) {
        perror("stdout");
        exit(1);
    }
}

/* Call with the mutex held and no pending read in this slot. */
static void start_read(struct client *c)
{
    struct aiocb *req = &c->request;

    memset(req, 0, sizeof *req);
    req->aio_fildes = c->fd;
    req->aio_buf = c->buf;
    req->aio_nbytes = sizeof c->buf;
    req->aio_sigevent.sigev_notify = SIGEV_SIGNAL;
    req->aio_sigevent.sigev_signo = SIGUSR1;

    if (aio_read(req) == -1) {
        perror("aio_read");
        close(c->fd);
        c->fd = -1;
    }
}

static void *accept_loop(void *arg)
{
    int listener = *(int *)arg;

    for (;;) {
        int fd = accept(listener, NULL, NULL);
        int i;

        if (fd == -1) {
            if (errno == EINTR)
                continue;
            perror("accept");
            exit(1);
        }

        pthread_mutex_lock(&lock);
        for (i = 0; i < MAX_CLIENTS && clients[i].fd != -1; ++i) {}
        if (i < MAX_CLIENTS) {
            clients[i].fd = fd;
            start_read(&clients[i]);
        } else {
            close(fd);
        }
        pthread_mutex_unlock(&lock);
    }
}

static int serve(int listener)
{
    pthread_t thread;
    sigset_t signals;
    int i, signo, error;

    sigemptyset(&signals);
    sigaddset(&signals, SIGUSR1);

    error = pthread_sigmask(SIG_BLOCK, &signals, NULL);
    if (error != 0) {
        errno = error;
        perror("pthread_sigmask");
        return 1;
    }

    for (i = 0; i < MAX_CLIENTS; ++i)
        clients[i].fd = -1;

    error = pthread_create(&thread, NULL, accept_loop, &listener);
    if (error != 0) {
        errno = error;
        perror("pthread_create");
        return 1;
    }

    for (;;) {
        error = sigwait(&signals, &signo);
        if (error == EINTR)
            continue;
        if (error != 0) {
            errno = error;
            perror("sigwait");
            exit(1);
        }

        /* Notifications can merge, so check every active request. */
        for (i = 0; i < MAX_CLIENTS; ++i) {
            struct client *c = &clients[i];
            char data[BUF_SIZE];
            ssize_t n = 0;

            pthread_mutex_lock(&lock);
            if (c->fd != -1) {
                error = aio_error(&c->request);
                if (error == -1) {
                    perror("aio_error");
                    exit(1);
                }

                if (error != EINPROGRESS) {
                    n = aio_return(&c->request);
                    if (n > 0) {
                        memcpy(data, c->buf, (size_t)n);
                        start_read(c);
                    } else {
                        if (error != 0) {
                            errno = error;
                            perror("async read");
                        }
                        close(c->fd);
                        c->fd = -1;
                    }
                }
            }
            pthread_mutex_unlock(&lock);

            if (n > 0)
                print_upper(data, (size_t)n);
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
