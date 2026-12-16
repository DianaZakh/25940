#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/un.h>

#ifndef SOCK_PATH
#define SOCK_PATH "/tmp/socket32"
#endif
#define REPEAT 17

int main(int argc, char *argv[])
{
    int fd;
    int stop = 0;
    struct sockaddr_un addr;

    if (argc != 2) {
        printf("Usage: %s <text>\n", argv[0]);
        return 1;
    }

    fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (fd < 0) {
        perror("socket");
        return 1;
    }

    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    strcpy(addr.sun_path, SOCK_PATH);

    if (connect(fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("connect");
        close(fd);
        return 1;
    }

    srand((unsigned int)time(NULL) ^ (unsigned int)getpid());

    for (int k = 0; k < REPEAT && !stop; k++) {
        for (int i = 0; argv[1][i] != '\0'; i++) {
            if (write(fd, &argv[1][i], 1) < 0) {
                perror("write");
                stop = 1;
                break;
            }
            usleep(20000 + (useconds_t)(rand() % 60000)); /* 0.02..0.08 sec */
        }
    }

    close(fd);
    return 0;
}
