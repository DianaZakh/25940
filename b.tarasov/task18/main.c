#define _POSIX_C_SOURCE 200809L
#define _FILE_OFFSET_BITS 64

#include <grp.h>
#include <inttypes.h>
#include <libgen.h>
#include <pwd.h>
#include <stdio.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <time.h>

static void format_mode(mode_t mode, char text[11])
{
    const mode_t bits[] = {
        S_IRUSR, S_IWUSR, S_IXUSR,
        S_IRGRP, S_IWGRP, S_IXGRP,
        S_IROTH, S_IWOTH, S_IXOTH
    };
    const char letters[] = "rwxrwxrwx";
    int i;

    if (S_ISDIR(mode))
        text[0] = 'd';
    else if (S_ISREG(mode))
        text[0] = '-';
    else
        text[0] = '?';

    for (i = 0; i < 9; ++i)
        text[i + 1] = (mode & bits[i]) ? letters[i] : '-';

    text[10] = '\0';
}

static int print_entry(char *path)
{
    struct stat st;
    struct passwd *pw;
    struct group *gr;
    struct tm *local;
    char mode[11];
    char uid_text[32], gid_text[32];
    char size_text[32] = "";
    char date[32];
    const char *owner, *group;

    if (lstat(path, &st) == -1) {
        perror(path);
        return 1;
    }

    format_mode(st.st_mode, mode);

    pw = getpwuid(st.st_uid);
    if (pw) {
        owner = pw->pw_name;
    } else {
        snprintf(uid_text, sizeof uid_text, "%ju", (uintmax_t)st.st_uid);
        owner = uid_text;
    }

    gr = getgrgid(st.st_gid);
    if (gr) {
        group = gr->gr_name;
    } else {
        snprintf(gid_text, sizeof gid_text, "%ju", (uintmax_t)st.st_gid);
        group = gid_text;
    }

    if (S_ISREG(st.st_mode))
        snprintf(size_text, sizeof size_text, "%jd", (intmax_t)st.st_size);

    local = localtime(&st.st_mtime);
    if (!local || strftime(date, sizeof date, "%Y-%m-%d %H:%M:%S", local) == 0)
        snprintf(date, sizeof date, "%s", "?");

    printf("%s %4ju %-12s %-12s %12s %-19s %s\n",
           mode, (uintmax_t)st.st_nlink, owner, group,
           size_text, date, basename(path));

    return 0;
}

int main(int argc, char *argv[])
{
    char current[] = ".";
    int status = 0;
    int i;

    if (argc == 1)
        status = print_entry(current);

    for (i = 1; i < argc; ++i) {
        if (print_entry(argv[i]) != 0)
            status = 1;
    }

    if (fflush(stdout) == EOF) {
        perror("stdout");
        status = 1;
    }

    return status;
}
