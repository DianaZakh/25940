#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/un.h>
#include <unistd.h>
#include <string.h>
#include <ctype.h>

int main() {

	int sd = socket(AF_UNIX, SOCK_STREAM, 0);
	if (sd == -1) {
		perror("Cannot open a socket");
		return 1;
	}

	socklen_t size;
	fd_set active_fd_set, read_fd_set;

	struct sockaddr_un addr;
	addr.sun_family = AF_UNIX;
	strncpy(addr.sun_path, "/home/students/25900/d.zakharova2/25940/d.zakharova/30/link", sizeof(addr.sun_path) - 1);

	unlink("/home/students/25900/d.zakharova2/25940/d.zakharova/30/link");

	if (bind(sd, (struct sockaddr*)&addr, sizeof(addr)) == -1) {
		perror("Cannot bind a socket");
		return 1;
	}

	if (listen(sd, 5) == -1) {
		perror("Listen error");
		return 1;
	}
	FD_ZERO(&active_fd_set);
	FD_SET(sd, &active_fd_set);

	char buffer[BUFSIZ];
	int count;

	while (1) {
		read_fd_set = active_fd_set;
		if (select(FD_SETSIZE, &read_fd_set, NULL, NULL, NULL) < 0) {
			perror("Select error");
			return 1;
		}
		int j;
		for (j = 0; j < FD_SETSIZE; ++j) {
			if (FD_ISSET(j, &read_fd_set)) {
				if (j == sd) {
					int newcd;
					if ((newcd = accept(sd, NULL, NULL)) < 0) {
						perror("Accept error");
						return 1;
					}
					FD_SET(newcd, &active_fd_set);

				}
				else {
					count = read(j, buffer, BUFSIZ - 1);
					if (count <= 0) {
						close(j);
						FD_CLR(j, &active_fd_set);
						continue;
					}
					int i;
					for (i = 0; i < count; ++i) {
						buffer[i] = toupper(buffer[i]);
					}
					buffer[count] = 0;
					puts(buffer);
				}

			}
		}
	}

	close(sd);
	return 0;
}
