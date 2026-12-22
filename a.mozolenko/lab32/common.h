#ifndef LAB30_COMMON_H
#define LAB30_COMMON_H
#include <stddef.h>
#define SOCKET_BUFFER 4096
int send_all(int fd, const char *data, size_t length);
int uppercase_write(int input, int output);
int uppercase_chunk(int input, int output);
int start_server(const char *path, int backlog);
int run_client(int argc, char *argv[]);
int close_socket(int fd);
#endif
