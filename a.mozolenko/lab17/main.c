#define _POSIX_C_SOURCE 200112L
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <termios.h>
#include <unistd.h>
#define MAX_LINE 40
static int
write_all(const char *data, size_t length)
{
    while (length != 0) {
        ssize_t bytes = write(STDOUT_FILENO, data, length);
        if (bytes == -1) {
            if (errno == EINTR) {
                continue;
            }
            return -1;
        }
        if (bytes == 0) {
            errno = EIO;
            return -1;
        }
        data += bytes;
        length -= (size_t)bytes;
    }
    return 0;
}
static int
erase_one(size_t *length)
{
    static const char backspace[] = "\b \b";
    if (*length == 0) {
        return write_all("\a", 1);
    }
    --*length;
    return write_all(backspace, sizeof(backspace) - 1);
}
static int
erase_word(char *line, size_t *length)
{
    while (*length != 0 && line[*length - 1] == ' ') {
        if (erase_one(length) == -1) {
            return -1;
        }
    }
    while (*length != 0 && line[*length - 1] != ' ') {
        if (erase_one(length) == -1) {
            return -1;
        }
    }
    return 0;
}
static int
newline_for_word(char *line, size_t *length, unsigned char next)
{
    size_t start = *length;
    size_t word;
    while (next != ' ' && start != 0 && line[start - 1] != ' ') {
        --start;
    }
    if (start == 0) {
        start = *length;
    }
    word = *length - start;
    while (*length > start) {
        if (erase_one(length) == -1) {
            return -1;
        }
    }
    if (write_all("\n", 1) == -1) {
        return -1;
    }
    memmove(line, line + start, word);
    *length = word;
    return write_all(line, word);
}
int
main(void)
{
    struct termios original;
    struct termios raw;
    size_t length = 0;
    char line[MAX_LINE + 1];
    int status = EXIT_FAILURE;
    if (!isatty(STDIN_FILENO) || tcgetattr(STDIN_FILENO, &original) == -1) {
        perror("terminal");
        return EXIT_FAILURE;
    }
    raw = original;
    raw.c_lflag &= (tcflag_t)~(ICANON | ECHO | ECHONL | ISIG | IEXTEN);
    raw.c_iflag &= (tcflag_t)~(IXON | IXOFF);
    raw.c_cc[VMIN] = 1;
    raw.c_cc[VTIME] = 0;
    if (tcsetattr(STDIN_FILENO, TCSANOW, &raw) == -1) {
        perror("tcsetattr");
        return EXIT_FAILURE;
    }
    for (;;) {
        unsigned char c;
        ssize_t bytes = read(STDIN_FILENO, &c, 1);
        if (bytes == -1) {
            if (errno == EINTR) {
                continue;
            }
            perror("read");
            goto cleanup;
        }
        if (bytes == 0) {
            goto cleanup;
        }
        if (c == 4) {
            if (length == 0) {
                status = EXIT_SUCCESS;
                break;
            }
            if (write_all("\a", 1) == -1) {
                goto cleanup;
            }
        } else if (c == original.c_cc[VERASE]) {
            if (erase_one(&length) == -1) {
                goto cleanup;
            }
        } else if (c == original.c_cc[VKILL]) {
            while (length != 0) {
                if (erase_one(&length) == -1) {
                    goto cleanup;
                }
            }
        } else if (c == 23) {
            if (erase_word(line, &length) == -1) {
                goto cleanup;
            }
        } else if (c >= 32 && c <= 126) {
            if (length == MAX_LINE && newline_for_word(line, &length, c) == -1) {
                goto cleanup;
            }
            line[length++] = (char)c;
            if (write_all(line + length - 1, 1) == -1) {
                goto cleanup;
            }
        } else if (c == '\n' || c == '\r') {
            line[length] = '\0';
            if (write_all(line, length) == -1 || write_all("\n", 1) == -1) {
                goto cleanup;
            }
            length = 0;
        } else if (write_all("\a", 1) == -1) {
            goto cleanup;
        }
    }
cleanup:
    if (tcsetattr(STDIN_FILENO, TCSANOW, &original) == -1) {
        perror("restore terminal");
        status = EXIT_FAILURE;
    }
    return status;
}
