#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

static int send_all(int fd, const char *buf, size_t size)
{
    while (size > 0) {
        ssize_t n = write(fd, buf, size);

        if (n == -1 && errno == EINTR)
            continue;
        if (n <= 0) {
            if (n == 0)
                errno = EIO;
            return -1;
        }

        buf += n;
        size -= (size_t)n;
    }
    return 0;
}

int main(int argc, char *argv[])
{
    struct sockaddr_un addr;
    char buf[4096];
    int fd, status = 0;

    if (argc < 2 || argc > 3 || strlen(argv[1]) >= sizeof addr.sun_path) {
        fprintf(stderr, "Usage: %s socket-path [text]\n", argv[0]);
        return 2;
    }

    if (signal(SIGPIPE, SIG_IGN) == SIG_ERR) {
        perror("signal");
        return 1;
    }

    memset(&addr, 0, sizeof addr);
    addr.sun_family = AF_UNIX;
    strcpy(addr.sun_path, argv[1]);

    fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (fd == -1) {
        perror("socket");
        return 1;
    }
    if (connect(fd, (struct sockaddr *)&addr, sizeof addr) == -1) {
        perror("connect");
        close(fd);
        return 1;
    }

    if (argc == 3) {
        if (send_all(fd, argv[2], strlen(argv[2])) == -1 ||
            send_all(fd, "\n", 1) == -1) {
            perror("write socket");
            status = 1;
        }
    } else {
        for (;;) {
            ssize_t n = read(STDIN_FILENO, buf, sizeof buf);

            if (n == 0)
                break;
            if (n == -1 && errno == EINTR)
                continue;
            if (n == -1 || send_all(fd, buf, (size_t)n) == -1) {
                perror(n == -1 ? "read stdin" : "write socket");
                status = 1;
                break;
            }
        }
    }

    close(fd);
    return status;
}
