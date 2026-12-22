#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/un.h>
#include <unistd.h>
#include <string.h>

int main() {

	int sd = socket(AF_UNIX, SOCK_STREAM, 0);
	if (sd == -1) {
		perror("Cannot open a socket");
		return 1;
	}

	struct sockaddr_un addr;
	addr.sun_family = AF_UNIX;
	strncpy(addr.sun_path, "/home/students/25900/d.zakharova2/25940/d.zakharova/31/link", sizeof(addr.sun_path) - 1);

	if ((connect(sd, (struct sockaddr*)&addr, sizeof(addr))) == -1) {
		perror("Cannot connect to the server");
		return 1;
	}

	char buffer[] = "QwertyuIop\nasDfghjkl\nzxCVbnm";
	write(sd, buffer, sizeof(buffer));


	close(sd);
	return 0;
}
