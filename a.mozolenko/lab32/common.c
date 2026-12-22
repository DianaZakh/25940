#define _POSIX_C_SOURCE 200112L
#include <ctype.h>
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include "common.h"
int
send_all(int fd, const char *data, size_t length)
{
    while (length != 0) {
        ssize_t bytes = write(fd, data, length);
        if (bytes == -1) {
            if (errno == EINTR) continue;
            return -1;
        }
        if (bytes == 0) { errno = EIO; return -1; }
        data += bytes;
        length -= (size_t)bytes;
    }
    return 0;
}
int
uppercase_chunk(int input, int output)
{
    char buffer[SOCKET_BUFFER];
    for (;;) {
        ssize_t bytes = read(input, buffer, sizeof(buffer));
        size_t i;
        if (bytes == -1) {
            if (errno == EINTR) continue;
            return -1;
        }
        if (bytes == 0) return 0;
        for (i = 0; i < (size_t)bytes; ++i) {
            buffer[i] = (char)toupper((unsigned char)buffer[i]);
        }
        return send_all(output, buffer, (size_t)bytes) == -1 ? -1 : 1;
    }
}
int
uppercase_write(int input, int output)
{
    int result;
    do {
        result = uppercase_chunk(input, output);
    } while (result > 0);
    return result;
}
int
close_socket(int fd)
{
    if (close(fd) == -1) {
        perror("close");
        return -1;
    }
    return 0;
}
static int
socket_address(struct sockaddr_un *address, const char *path)
{
    size_t length = strlen(path);
    if (length == 0 || length >= sizeof(address->sun_path)) {
        fprintf(stderr, "Socket path is empty or too long\n");
        return -1;
    }
    memset(address, 0, sizeof(*address));
    address->sun_family = AF_UNIX;
    memcpy(address->sun_path, path, length + 1);
    return 0;
}
int
start_server(const char *path, int backlog)
{
    struct sockaddr_un address;
    int fd;
    if (socket_address(&address, path) == -1) return -1;
    fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (fd == -1) { perror("socket"); return -1; }
    if (bind(fd, (struct sockaddr *)&address, sizeof(address)) == -1) {
        perror("bind");
        close_socket(fd);
        return -1;
    }
    if (listen(fd, backlog) == -1) {
        perror("listen");
        close_socket(fd);
        if (unlink(path) == -1) perror("unlink");
        return -1;
    }
    return fd;
}
int
run_client(int argc, char *argv[])
{
    struct sockaddr_un address;
    int fd;
    int status = EXIT_FAILURE;
    if (argc != 3) {
        fprintf(stderr, "Usage: %s socket-path text\n", argv[0]);
        return EXIT_FAILURE;
    }
    if (socket_address(&address, argv[1]) == -1) return EXIT_FAILURE;
    if (signal(SIGPIPE, SIG_IGN) == SIG_ERR) {
        perror("signal");
        return EXIT_FAILURE;
    }
    fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (fd == -1) { perror("socket"); return EXIT_FAILURE; }
    if (connect(fd, (struct sockaddr *)&address, sizeof(address)) == -1) {
        perror("connect");
    } else if (send_all(fd, argv[2], strlen(argv[2])) == -1) {
        perror("write socket");
    } else {
        status = EXIT_SUCCESS;
    }
    return close_socket(fd) == -1 ? EXIT_FAILURE : status;
}
