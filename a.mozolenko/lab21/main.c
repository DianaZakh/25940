#define _POSIX_C_SOURCE 200112L

#include <inttypes.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int
main(void)
{
    sigset_t signals;
    uintmax_t interrupts = 0;

    if (sigemptyset(&signals) == -1 || sigaddset(&signals, SIGINT) == -1 ||
        sigaddset(&signals, SIGQUIT) == -1 ||
        sigprocmask(SIG_BLOCK, &signals, NULL) == -1) {
        perror("block signals");
        return EXIT_FAILURE;
    }
    for (;;) {
        int signo;
        int error = sigwait(&signals, &signo);

        if (error != 0) {
            fprintf(stderr, "sigwait: %s\n", strerror(error));
            return EXIT_FAILURE;
        }
        if (signo == SIGQUIT) {
            break;
        }
        if (putchar('\a') == EOF || fflush(stdout) == EOF) {
            perror("stdout");
            return EXIT_FAILURE;
        }
        if (interrupts != UINTMAX_MAX) {
            ++interrupts;
        }
    }
    if (printf("Beep count: %ju\n", interrupts) < 0 ||
        fflush(stdout) == EOF) {
        perror("stdout");
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
