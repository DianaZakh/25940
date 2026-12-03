#include <unistd.h>
#include <stdio.h>
#include <sys/wait.h>
extern char** environ;

int main() {
    pid_t pid = fork();
    if (pid < 0) {
        fprintf(stderr, "Ошибка при создании дочернего процесса\n");
        return 1;
    } else if (pid == 0) {
        char * const arg1 = "input.txt";
        char * const argEnd = NULL;
        char * const argList[] = {"cat", arg1, argEnd };
        execve("/usr/bin/cat", argList, environ);
    } else {
        printf("input.txt\n");
        waitpid(pid, NULL, 0);
        printf("Дочерний процесс завершен!\n");
    }
}