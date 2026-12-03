#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <termios.h>
#include <unistd.h>

enum {
    WIDTH = 40,
    CTRL_D = 4,
    CTRL_W = 23
};

static struct termios saved;
static char line[WIDTH];
static size_t used = 0;

static void restore_terminal(void)
{
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &saved);
}

static void on_signal(int sig)
{
    restore_terminal();
    _exit(128 + sig);
}

static void put(const char *text, size_t size)
{
    while (size > 0) {
        ssize_t n = write(STDOUT_FILENO, text, size);

        if (n == -1 && errno == EINTR)
            continue;

        if (n <= 0) {
            if (n == 0)
                errno = EIO;
            perror("write");
            exit(1);
        }

        text += n;
        size -= (size_t)n;
    }
}

static void beep(void)
{
    put("\a", 1);
}

/* 1 = byte, 0 = EOF or timeout, -1 = error. */
static int read_byte(unsigned char *c, int timeout)
{
    if (timeout >= 0) {
        struct pollfd p;
        int result;

        p.fd = STDIN_FILENO;
        p.events = POLLIN;

        do {
            result = poll(&p, 1, timeout);
        } while (result == -1 && errno == EINTR);

        if (result <= 0)
            return result;
    }

    for (;;) {
        ssize_t n = read(STDIN_FILENO, c, 1);

        if (n == -1 && errno == EINTR)
            continue;

        return (int)n;
    }
}

/* 1 = byte, 2 = escape sequence, 0 = EOF, -1 = error. */
static int read_key(unsigned char *c)
{
    static int pending = -1;
    unsigned char next;
    int result, i;

    if (pending >= 0) {
        *c = (unsigned char)pending;
        pending = -1;
    } else {
        result = read_byte(c, -1);

        if (result <= 0)
            return result;
    }

    if (*c != 27)
        return 1;

    result = read_byte(&next, 200);

    if (result < 0)
        return -1;

    if (result == 0)
        return 2;

    if (next != '[' && next != 'O') {
        pending = next;
        return 2;
    }

    for (i = 0; i < 32; ++i) {
        result = read_byte(&next, 200);

        if (result < 0)
            return -1;

        if (result == 0)
            return 2;

        if (next >= 0x40 && next <= 0x7e)
            return 2;

        if (next < 0x20 || next > 0x3f) {
            pending = next;
            return 2;
        }
    }

    return 2;
}

static void erase_one(void)
{
    if (used > 0) {
        --used;
        put("\b \b", 3);
    }
}

static void erase_line(void)
{
    while (used > 0)
        erase_one();
}

static void erase_word(void)
{
    while (used > 0 && line[used - 1] == ' ')
        erase_one();

    while (used > 0 && line[used - 1] != ' ')
        erase_one();
}

static void add_char(char c)
{
    if (used == WIDTH) {
        size_t start = used;

        if (c != ' ') {
            while (start > 0 && line[start - 1] != ' ')
                --start;
        }

        if (start > 0 && start < used) {
            char word[WIDTH];
            size_t length = used - start;

            memcpy(word, line + start, length);

            while (used > start)
                erase_one();

            put("\r\n", 2);

            memcpy(line, word, length);
            used = length;
            put(line, used);
        } else {
            /* A word longer than WIDTH must be split. */
            put("\r\n", 2);
            used = 0;
        }
    }

    line[used++] = c;
    put(&c, 1);
}

int main(void)
{
    struct termios mode;
    struct sigaction action;
    const int signals[] = {
        SIGHUP, SIGINT, SIGQUIT, SIGTERM
    };
    long disabled;
    size_t i;

    if (!isatty(STDIN_FILENO) || !isatty(STDOUT_FILENO)) {
        fprintf(stderr, "Run this program in a terminal.\n");
        return 1;
    }

    if (tcgetattr(STDIN_FILENO, &saved) == -1) {
        perror("tcgetattr");
        return 1;
    }

    if (atexit(restore_terminal) != 0) {
        fprintf(stderr, "Cannot register terminal cleanup.\n");
        return 1;
    }

    memset(&action, 0, sizeof action);
    action.sa_handler = on_signal;
    sigfillset(&action.sa_mask);

    for (i = 0; i < sizeof signals / sizeof signals[0]; ++i) {
        if (sigaction(signals[i], &action, NULL) == -1) {
            perror("sigaction");
            return 1;
        }
    }

    disabled = fpathconf(STDIN_FILENO, _PC_VDISABLE);

    mode = saved;

    mode.c_lflag &= ~(ICANON | ECHO | ECHONL | ISIG | IEXTEN);
    mode.c_iflag &= ~(IXON | IXOFF | ICRNL | INLCR | IGNCR);
    mode.c_oflag &= ~OPOST;

    mode.c_cc[VMIN] = 1;
    mode.c_cc[VTIME] = 0;

    if (tcsetattr(STDIN_FILENO, TCSANOW, &mode) == -1) {
        perror("tcsetattr");
        return 1;
    }

    for (;;) {
        unsigned char c;
        int result = read_key(&c);

        if (result == 0)
            break;

        if (result < 0) {
            perror("read_key");
            return 1;
        }

        if (result == 2) {
            beep();
            continue;
        }

        if (c == saved.c_cc[VERASE] && c != disabled) {
            erase_one();
        } else if (c == saved.c_cc[VKILL] && c != disabled) {
            erase_line();
        } else if (c == CTRL_W) {
            erase_word();
        } else if (c == CTRL_D) {
            if (used == 0)
                break;
        } else if (c >= ' ' && c <= '~') {
            add_char((char)c);
        } else {
            beep();
        }
    }

    return 0;
}
