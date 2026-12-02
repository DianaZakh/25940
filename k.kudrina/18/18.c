#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <pwd.h>
#include <grp.h>
#include <time.h>
#include <unistd.h>
#include <libgen.h>

int main(int argc, char *argv[])
{
    if (argc < 2) {
        //fprintf(stderr, "Point file or directory name\n", argv[0]);
        argc++;
        argv[1]=".";
        //return 1;
    }

    for (int i = 1; i < argc; i++) {
        struct stat st;

        if (lstat(argv[i], &st) < 0) {
            perror(argv[i]);
            continue;
        }

        char type;
        if (S_ISDIR(st.st_mode)) type = 'd';
        else if (S_ISREG(st.st_mode)) type = '-';
        else type = '?';

        char perms[10];
        perms[0] = (st.st_mode & S_IRUSR) ? 'r' : '-';
        perms[1] = (st.st_mode & S_IWUSR) ? 'w' : '-';
        perms[2] = (st.st_mode & S_IXUSR) ? 'x' : '-';
        perms[3] = (st.st_mode & S_IRGRP) ? 'r' : '-';
        perms[4] = (st.st_mode & S_IWGRP) ? 'w' : '-';
        perms[5] = (st.st_mode & S_IXGRP) ? 'x' : '-';
        perms[6] = (st.st_mode & S_IROTH) ? 'r' : '-';
        perms[7] = (st.st_mode & S_IWOTH) ? 'w' : '-';
        perms[8] = (st.st_mode & S_IXOTH) ? 'x' : '-';
        perms[9] = '\0';

        struct passwd *pw = getpwuid(st.st_uid);
        struct group  *gr = getgrgid(st.st_gid);
        const char *uname = pw ? pw->pw_name : "?";
        const char *gname = gr ? gr->gr_name : "?";

        char sizebuf[32] = "";
        // Размер только для файлов
        if (S_ISREG(st.st_mode))
            snprintf(sizebuf, sizeof(sizebuf), "%ld", (long)st.st_size);

        char timebuf[64];
        struct tm *tm = localtime(&st.st_mtime);
        strftime(timebuf, sizeof(timebuf), "%b %e %H:%M", tm);

        char *tmp  = strdup(argv[i]);
        char *base = basename(tmp);

        printf("%c%s %3lu %-8s %-8s %8s %s %s\n", type, perms, 
            (unsigned long)st.st_nlink, uname, gname, sizebuf, timebuf, base);

        free(tmp);
    }
    return 0;
}