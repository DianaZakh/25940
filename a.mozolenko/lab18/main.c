#define _POSIX_C_SOURCE 200112L
#define _FILE_OFFSET_BITS 64
#include <grp.h>
#include <inttypes.h>
#include <pwd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>

static char
file_type(mode_t mode)
{
    if (S_ISDIR(mode)) return 'd';
    if (S_ISREG(mode)) return '-';
    return '?';
}

static void
permissions(char *text, mode_t mode)
{
    const mode_t bits[] = { S_IRUSR, S_IWUSR, S_IXUSR, S_IRGRP, S_IWGRP,
        S_IXGRP, S_IROTH, S_IWOTH, S_IXOTH };
    size_t i;
    for (i = 0; i < sizeof(bits) / sizeof(bits[0]); ++i) {
        text[i] = (mode & bits[i]) != 0 ? "rwxrwxrwx"[i] : '-';
    }
    text[9] = '\0';
}

int
main(int argc, char *argv[])
{
    int i;
    int status = EXIT_SUCCESS;
    if (argc < 2) {
        fprintf(stderr, "Usage: %s file ...\n", argv[0]);
        return EXIT_FAILURE;
    }
    for (i = 1; i < argc; ++i) {
        struct stat info;
        struct passwd *owner;
        struct group *group;
        char mode[10];
        char date[32];
        char owner_id[32];
        char group_id[32];
        const char *name = argv[i];
        const char *end = name + strlen(name);
        struct tm *modified;
        if (lstat(argv[i], &info) == -1) {
            perror(argv[i]);
            status = EXIT_FAILURE;
            continue;
        }
        owner = getpwuid(info.st_uid);
        group = getgrgid(info.st_gid);
        modified = localtime(&info.st_mtime);
        if (modified == NULL ||
            strftime(date, sizeof(date), "%b %d %H:%M", modified) == 0) {
            fprintf(stderr, "%s: unable to resolve metadata\n", argv[i]);
            status = EXIT_FAILURE;
            continue;
        }
        permissions(mode, info.st_mode);
        while (end > name + 1 && end[-1] == '/') --end;
        if (!(end == name + 1 && *name == '/')) {
            const char *start = end;
            while (start > name && start[-1] != '/') --start;
            name = start;
        }
        (void)snprintf(owner_id, sizeof(owner_id), "%ju", (uintmax_t)info.st_uid);
        (void)snprintf(group_id, sizeof(group_id), "%ju", (uintmax_t)info.st_gid);
        if (printf("%c%s %3ju %-8s %-8s ", file_type(info.st_mode), mode,
            (uintmax_t)info.st_nlink, owner == NULL ? owner_id : owner->pw_name,
            group == NULL ? group_id : group->gr_name) < 0 ||
            (S_ISREG(info.st_mode) ? printf("%10jd ", (intmax_t)info.st_size) :
            printf("           ")) < 0 || printf("%s ", date) < 0 ||
            fwrite(name, 1, (size_t)(end - name), stdout) != (size_t)(end - name) ||
            putchar('\n') == EOF) {
            perror("stdout");
            return EXIT_FAILURE;
        }
    }
    if (fflush(stdout) == EOF) {
        perror("stdout");
        return EXIT_FAILURE;
    }
    return status;
}
