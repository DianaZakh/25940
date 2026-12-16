#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/select.h>

#define SOCK_PATH "/tmp/socket31"

int main()
{
    int srv, cfd, fd, maxfd;
    ssize_t n;
    struct sockaddr_un addr;
    fd_set active, ready;
    char buf[128];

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

    FD_ZERO(&active);
    FD_SET(srv, &active);
    maxfd = srv;

    while (1) {
        ready = active;
        if (select(maxfd + 1, &ready, NULL, NULL, NULL) < 0) {
            perror("select");
            break;
        }

        for (fd = 0; fd <= maxfd; fd++) {
            if (!FD_ISSET(fd, &ready)) continue;

            if (fd == srv) {
                cfd = accept(srv, NULL, NULL);
                if (cfd < 0) {
                    perror("accept");
                    continue;
                }
                FD_SET(cfd, &active);
                if (cfd > maxfd) maxfd = cfd;
            } else {
                n = read(fd, buf, sizeof(buf));
                if (n <= 0) {
                    close(fd);
                    FD_CLR(fd, &active);
                } else {
                    for (int i = 0; i < n; i++) {
                        buf[i] = (char)toupper((unsigned char)buf[i]);
                    }
                    if (write(1, buf, (size_t)n) < 0) perror("write");
                }
            }
        }
    }

    close(srv);
    unlink(SOCK_PATH);
    return 0;
}
