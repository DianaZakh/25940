#define _POSIX_C_SOURCE 200809L

#include <ctype.h>
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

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

int main(int argc, char *argv[])
{
    struct sockaddr_un addr;
    char buf[4096];
    int listener, fd, status = 0;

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

    if (listen(listener, 1) == -1) {
        perror("listen");
        close(listener);
        return 1;
    }

    do {
        fd = accept(listener, NULL, NULL);
    } while (fd == -1 && errno == EINTR);

    close(listener);
    if (fd == -1) {
        perror("accept");
        return 1;
    }

    for (;;) {
        ssize_t n = read(fd, buf, sizeof buf);
        ssize_t i;

        if (n == 0)
            break;
        if (n == -1) {
            if (errno == EINTR)
                continue;
            perror("read");
            status = 1;
            break;
        }

        for (i = 0; i < n; ++i)
            buf[i] = (char)toupper((unsigned char)buf[i]);

        if (fwrite(buf, 1, (size_t)n, stdout) != (size_t)n ||
            fflush(stdout) == EOF) {
            perror("stdout");
            status = 1;
            break;
        }
    }

    close(fd);
    return status;
}
