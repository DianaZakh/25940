#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <sys/stat.h>
#include <string.h>
#include <time.h>
#include <pwd.h>
#include <grp.h>
#include <libgen.h>

int main(int argc, char* argv[]) {

	char modeS[11];
	unsigned long long size;
	unsigned long long links;
	char ownerS[33];
	char groupS[33];

	for (int i = 1; i < argc; ++i) {
		struct stat statbuf;
		if (lstat(argv[i], &statbuf) == -1) {
			printf("%s not found", argv[i]);
			continue;
		}
		mode_t mode = statbuf.st_mode;
		strcpy(modeS, "?rwxrwxrwx\0");
		for (int r = 0; r < 9; ++r) {
			mode_t mask = 1 << r;
			if ((mode & mask) == 0) {
				modeS[9 - r] = '-';
			}
		}

		size = 0;

		if (S_ISDIR(mode)) {
			modeS[0] = 'd';
			size = (unsigned long long)statbuf.st_size;
		}
		if (S_ISREG(mode)) {
			modeS[0] = '-';
			size = (unsigned long long)statbuf.st_size;
		}
		links = (unsigned long long)statbuf.st_nlink;

		struct passwd* pw = getpwuid(statbuf.st_uid);
		if (pw != NULL)
			strncpy(ownerS, pw->pw_name, sizeof(ownerS));
		else
			sprintf(ownerS, "%llu", (unsigned long long)statbuf.st_uid);

		struct group* grp = getgrgid(statbuf.st_gid);
		if (grp != NULL)
			strncpy(groupS, grp->gr_name, sizeof(groupS));
		else
			sprintf(groupS, "%llu", (unsigned long long)statbuf.st_gid);

		char* base = basename(argv[i]);
		size_t name_size = strlen(base) + 1;
		char* name = malloc(name_size);
		strncpy(name, base, name_size);

		time_t currentTime = time(NULL);
		int currentYear = localtime(&currentTime)->tm_year;
		struct tm* ltm = localtime(&statbuf.st_mtime);
		char mtime[13];
		if (currentYear == ltm->tm_year)
			strftime(mtime, sizeof(mtime), "%b %e %R", ltm);
		else
			strftime(mtime, sizeof(mtime), "%b %e  %Y", ltm);

		printf("%s   %d %s %s   %6d %s %s\n", modeS, links, ownerS, groupS, size, mtime, name);

		free(name);
	}
	return 0;
}
