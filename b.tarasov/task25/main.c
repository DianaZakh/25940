#define _POSIX_C_SOURCE 200809L

#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

static int write_all(int fd, const char *buf, size_t size)
{
    while (size > 0) {
        ssize_t n = write(fd, buf, size);

        if (n < 0 && errno == EINTR)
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

static int uppercase_from_pipe(int fd)
{
    char buf[256];

    for (;;) {
        ssize_t n = read(fd, buf, sizeof buf);
        ssize_t i;

        if (n == 0)
            return 0;
        if (n < 0) {
            if (errno == EINTR)
                continue;
            perror("read");
            return 1;
        }

        for (i = 0; i < n; ++i)
            buf[i] = (char)toupper((unsigned char)buf[i]);

        if (write_all(STDOUT_FILENO, buf, (size_t)n) == -1) {
            perror("write stdout");
            return 1;
        }
    }
}

int main(int argc, char *argv[])
{
    int ends[2];
    int status, failed = 0;
    pid_t pid, result;
    const char *text = "Hello, Unix! abc XYZ 123";

    if (argc > 2) {
        fprintf(stderr, "Usage: %s [text]\n", argv[0]);
        return 2;
    }
    if (argc == 2)
        text = argv[1];

    if (pipe(ends) == -1) {
        perror("pipe");
        return 1;
    }

    pid = fork();
    if (pid == -1) {
        perror("fork");
        close(ends[0]);
        close(ends[1]);
        return 1;
    }

    if (pid == 0) {
        int code;

        close(ends[1]);
        code = uppercase_from_pipe(ends[0]);
        close(ends[0]);
        _exit(code);
    }

    close(ends[0]);
    if (write_all(ends[1], text, strlen(text)) == -1 ||
        write_all(ends[1], "\n", 1) == -1) {
        perror("write pipe");
        failed = 1;
    }
    close(ends[1]);

    do {
        result = waitpid(pid, &status, 0);
    } while (result == -1 && errno == EINTR);

    if (result == -1) {
        perror("waitpid");
        return 1;
    }

    return failed || !WIFEXITED(status) || WEXITSTATUS(status) != 0;
}
