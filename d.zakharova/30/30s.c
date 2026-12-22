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

	struct sockaddr_un addr;
	addr.sun_family = AF_UNIX;
	strncpy(addr.sun_path, "/home/students/25900/d.zakharova2/25940/d.zakharova/30/link", sizeof(addr.sun_path)-1);

	unlink("/home/students/25900/d.zakharova2/25940/d.zakharova/30/link");

	if (bind(sd, (struct sockaddr*)&addr, sizeof(addr))  == -1) {
		perror("Cannot bind a socket");
		return 1;
	}

	if (listen(sd, 1) == -1) {
		perror("Listen error");
		return 1;
	}
	int cd = 0;
	if ((cd = accept(sd, NULL, NULL)) == -1) {
		perror("Accept error");
		return 1;
	}

	char buffer[BUFSIZ];
	int count;
	while ((count = read(cd, buffer, BUFSIZ-1)) > 0) {
		int i;
		for (i = 0; i < count; ++i) {
			buffer[i] = toupper((unsigned char)buffer[i]);
		}
		buffer[count] = 0;
		puts(buffer);
	}

	close(sd);
	close(cd);
	return 0;
}
