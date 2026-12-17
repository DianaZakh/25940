#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <signal.h>
#include <termios.h>

int count = 0;
char bell = '\a';
struct termios savedtty;



void ring(int signum) {
	++count;
	write(1, &bell, 1);
}

void quit(int signum) {
	printf("The bell rang %d times\n", count);
	tcsetattr(0, TCSANOW, &savedtty);
	exit(0);
}

int main()
{
	struct termios tty;
	if (!isatty(0)) {
		perror("no stdout found");
		return 1;
	}
	if (tcgetattr(0, &tty) == -1) {
		perror("cannot get terminal interface flags");
		return 2;
	}
	savedtty = tty;

	sigset(SIGINT, ring);
	sigset(SIGQUIT, quit);

	tty.c_lflag &= ~ECHO;
	if (tcsetattr(0, TCSANOW, &tty) == -1) {
		perror("cannot set terminal interface flags");
		return 3;
	}

	while (1) sleep(100);

	return 0;
}
