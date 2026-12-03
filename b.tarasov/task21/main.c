#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <unistd.h>

int main(void)
{
    sigset_t signals;
    unsigned long count = 0;
    int signo;

    sigemptyset(&signals);
    sigaddset(&signals, SIGINT);
    sigaddset(&signals, SIGQUIT);

    if (sigprocmask(SIG_BLOCK, &signals, NULL) == -1) {
        perror("sigprocmask");
        return 1;
    }

    printf("PID: %ld. Ctrl+C: beep. Ctrl+\\: quit.\n", (long)getpid());
    fflush(stdout);

    for (;;) {
        int error = sigwait(&signals, &signo);

        if (error != 0) {
            errno = error;
            perror("sigwait");
            return 1;
        }

        if (signo == SIGQUIT) {
            if (printf("\nBeeps: %lu\n", count) < 0 || fflush(stdout) == EOF) {
                perror("stdout");
                return 1;
            }
            return 0;
        }

        if (signo == SIGINT) {
            if (putchar('\a') == EOF || fflush(stdout) == EOF) {
                perror("stdout");
                return 1;
            }
            ++count;
        }
    }
}
