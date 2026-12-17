#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <signal.h>
#include <unistd.h>
#include <aio.h>
#include <sys/socket.h>
#include <sys/un.h>

#define SOCK_PATH "/tmp/socket32"
#define MAX_CLIENTS 3

struct client {
    int fd;
    int active;
    char buf[128];
    struct aiocb cb;
};

static struct client clients[MAX_CLIENTS];

static void on_signal(int sig) {
    (void)sig;
}

static int start_read(struct client *c){
    memset(&c->cb, 0, sizeof(c->cb));
    c->cb.aio_fildes = c->fd;
    c->cb.aio_buf = c->buf;
    c->cb.aio_nbytes = sizeof(c->buf);
    c->cb.aio_offset = 0;
    c->cb.aio_sigevent.sigev_notify = SIGEV_SIGNAL;
    c->cb.aio_sigevent.sigev_signo = SIGUSR1;
    c->cb.aio_sigevent.sigev_value.sival_ptr = c;
    if (aio_read(&c->cb) < 0) return -1;

    c->active = 1;
    return 0;
}

static void close_client(struct client *c) {
    close(c->fd);
    c->fd = -1;
    c->active = 0;
}

static void check_clients(void) {
    int i, err;
    ssize_t n;

    for (i = 0; i < MAX_CLIENTS; i++) {
        struct client *c = &clients[i];
        if (c->fd == -1 || !c->active) continue;

        err = aio_error(&c->cb);
        if (err == EINPROGRESS) continue;

        n = aio_return(&c->cb);

        if (err != 0) {
            fprintf(stderr, "aio_read: %s\n", strerror(err));
            close_client(c);
        } else if (n > 0) {
            for (int k = 0; k < n; k++) {
                c->buf[k] = (char)toupper((unsigned char)c->buf[k]);
            }
            if (write(1, c->buf, (size_t)n) < 0) perror("write");
            if (start_read(c) < 0) {
                perror("aio_read");
                close_client(c);
            }
        } else close_client(c);
    }
}

int main() {
    int srv, cfd, i, alive;
    struct sockaddr_un addr;
    struct sigaction sa;
    sigset_t block, oldmask;

    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = on_signal;
    sigemptyset(&sa.sa_mask);
    if (sigaction(SIGUSR1, &sa, NULL) < 0) {
        perror("sigaction");
        return 1;
    }

    sigemptyset(&block);
    sigaddset(&block, SIGUSR1);
    if (sigprocmask(SIG_BLOCK, &block, &oldmask) < 0) {
        perror("sigprocmask");
        return 1;
    }

    for (i = 0; i < MAX_CLIENTS; i++) {
        clients[i].fd = -1;
        clients[i].active = 0;
    }

    srv = socket(AF_UNIX, SOCK_STREAM, 0);
    if (srv < 0) {
        perror("socket");
        return 1;
    }

    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    strcpy(addr.sun_path, SOCK_PATH);

    unlink(SOCK_PATH);
    if (bind(srv, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("bind");
        close(srv);
        return 1;
    }
    if (listen(srv, 3) < 0) {
        perror("listen");
        close(srv);
        return 1;
    }

    while (1) {
        for (i = 0; i < MAX_CLIENTS; i++) {
            cfd = accept(srv, NULL, NULL);
            if (cfd < 0) {
                if (errno == EINTR) {
                    i--;
                    continue;
                }
                perror("accept");
                close(srv);
                unlink(SOCK_PATH);
                return 1;
            }
            clients[i].fd = cfd;
            clients[i].active = 0;
            if (start_read(&clients[i]) < 0) {
                perror("aio_read");
                close_client(&clients[i]);
            }
        }

        while (1) {
            check_clients();

            alive = 0;
            for (i = 0; i < MAX_CLIENTS; i++) {
                if (clients[i].fd != -1) alive = 1;
            }
            if (!alive) break;
            sigsuspend(&oldmask);
        }
    }

    return 0;
}
