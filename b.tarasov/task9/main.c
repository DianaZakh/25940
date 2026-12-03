#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

int main(int argc, char *argv[])
{
    pid_t pid, result;
    int status;

    if (argc < 2 || argc > 3 ||
        (argc == 3 && strcmp(argv[2], "--no-wait") != 0)) {
        fprintf(stderr, "Usage: %s file [--no-wait]\n", argv[0]);
        return 2;
    }

    pid = fork();
    if (pid == -1) {
        perror("fork");
        return 1;
    }
    if (pid == 0) {
        execlp("cat", "cat", argv[1], (char *)NULL);
        perror("exec cat");
        _exit(127);
    }

    printf("Parent: started child %ld\n", (long)pid);
    fflush(stdout);

    if (argc == 3) {
        printf("Parent: leaving without waiting\n");
        return 0;
    }

    do {
        result = waitpid(pid, &status, 0);
    } while (result == -1 && errno == EINTR);

    if (result == -1) {
        perror("waitpid");
        return 1;
    }

    printf("Parent: child finished\n");
    return WIFEXITED(status) ? WEXITSTATUS(status) : 1;
}
