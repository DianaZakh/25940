#define _POSIX_C_SOURCE 200112L

#include <ctype.h>
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

static int
close_pipe(int fd)
{
    if (close(fd) == -1) {
        perror("close pipe");
        return -1;
    }
    return 0;
}

static int
copy_upper(int input, int output)
{
    char buffer[4096];

    for (;;) {
        ssize_t bytes = read(input, buffer, sizeof(buffer));
        size_t i;
        size_t offset = 0;

        if (bytes == -1) {
            if (errno == EINTR) continue;
            perror("read pipe");
            return -1;
        }
        if (bytes == 0) return 0;
        for (i = 0; i < (size_t)bytes; ++i) {
            buffer[i] = (char)toupper((unsigned char)buffer[i]);
        }
        while (offset < (size_t)bytes) {
            ssize_t written = write(output, buffer + offset,
                (size_t)bytes - offset);

            if (written == -1) {
                if (errno == EINTR) continue;
                perror("write stdout");
                return -1;
            }
            if (written == 0) {
                fprintf(stderr, "Short write to stdout\n");
                return -1;
            }
            offset += (size_t)written;
        }
    }
}

int
main(int argc, char *argv[])
{
    int pipefd[2];
    pid_t child;
    int status;
    int failed = 0;
    const char *text = argc > 1 ? argv[1] :
        "Parent sends Mixed Case Text through a pipe.\n";

    if (argc > 2) {
        fprintf(stderr, "Usage: %s [text]\n", argv[0]);
        return EXIT_FAILURE;
    }
    if (signal(SIGPIPE, SIG_IGN) == SIG_ERR) {
        perror("signal");
        return EXIT_FAILURE;
    }
    if (pipe(pipefd) == -1) {
        perror("pipe");
        return EXIT_FAILURE;
    }
    child = fork();
    if (child == -1) {
        perror("fork");
        close_pipe(pipefd[0]);
        close_pipe(pipefd[1]);
        return EXIT_FAILURE;
    }
    if (child == 0) {
        int result;

        if (close_pipe(pipefd[1]) == -1) _exit(EXIT_FAILURE);
        result = copy_upper(pipefd[0], STDOUT_FILENO);
        if (close_pipe(pipefd[0]) == -1) result = -1;
        _exit(result == 0 ? EXIT_SUCCESS : EXIT_FAILURE);
    }
    if (close_pipe(pipefd[0]) == -1) failed = 1;
    {
        size_t left = strlen(text);
        const char *p = text;

        while (!failed && left != 0) {
            ssize_t bytes = write(pipefd[1], p, left < 4096 ? left : 4096);

            if (bytes == -1) {
                if (errno == EINTR) continue;
                perror("write pipe");
                failed = 1;
                break;
            }
            if (bytes == 0) {
                fprintf(stderr, "Short write to pipe\n");
                failed = 1;
                break;
            }
            p += bytes;
            left -= (size_t)bytes;
        }
    }
    if (close_pipe(pipefd[1]) == -1) failed = 1;
    while (waitpid(child, &status, 0) == -1) {
        if (errno != EINTR) {
            perror("waitpid");
            return EXIT_FAILURE;
        }
    }
    return !failed && WIFEXITED(status) ? WEXITSTATUS(status) : EXIT_FAILURE;
}
