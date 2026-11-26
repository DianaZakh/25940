#include <string.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <signal.h>

extern char** environ;

int main(int argc, char* argv[]) {
    pid_t pid = fork();
    if (pid < 0) {
        // Ошибка при создании процесса
        fprintf(stderr, "Ошибка при создании дочернего процесса\n");
        return 1;
    } 
    else if (pid == 0) {
        char pathstart[20] = "/usr/bin/\0";
        if (argc<=1){
            printf("Передайте команду и её аргументы\n");
            return 1;
        }
        else{
            char * const path = strcat(pathstart, argv[1]);
            return execve(path, argv+1, environ);
        }
    } 
    else {
        int status;
        waitpid(pid, &status, 0);
        if (WIFEXITED(status)){
            printf("Код возврата: %d\n", WEXITSTATUS(status));
        }
        if (WIFSIGNALED(status)){
            printf("Команда прервана сигналом: %s\n", strsignal(WTERMSIG(status)));
        }
        if (WIFSTOPPED(status)){
            printf("Stopped: %d\n", WSTOPSIG(status));
        }
    }
}