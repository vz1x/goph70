#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <time.h>
#include <termios.h>
#include <signal.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
// TODO:
// non-canonical input
// turn off echo
// right exit

static struct termios old_termios, new_termios;

void reset_terminal()
{
	printf("\x1b[m"); // reset colors
	printf("\x1b[?25h"); // show cursor
	fflush(stdout);
	tcsetattr(STDIN_FILENO, TCSANOW, &old_termios);
}

void editor_refresh_screen()
{
	write(STDOUT_FILENO, "\x1b[2J", 4);
	write(STDOUT_FILENO, "\x1b[H", 3);
}

// for errors
void die(const char *s)
{
	reset_terminal();
	perror(s);
	exit(1);
}

void configure_terminal()
{
	if (tcgetattr(STDIN_FILENO, &old_termios) == -1) die("tcgetattr");
    atexit(reset_terminal);
	
	new_termios = old_termios;

	new_termios.c_lflag &= ~(ICANON | ECHO | ISIG);
	new_termios.c_iflag &= ~(IXON | ICRNL);

	// blocking read - prog wait while key is down
	new_termios.c_cc[VMIN] = 1;
	new_termios.c_cc[VTIME] = 0;

	tcsetattr(STDIN_FILENO, TCSANOW, &new_termios);

	//printf("\e[?25l"); // hide cursor
	if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &new_termios) == -1) die("tcsetattr");
}

#define CTRL_KEY(k) ((k) & 0x1f)

int read_key()
{
	int nread;
	char c;
	while ((nread = read(STDIN_FILENO, &c, 1)) != 1) {
		if (nread == -1 && errno != EAGAIN) die("read");
	}
	return (unsigned char)c;
}



int main(void)
{
	configure_terminal();
	editor_refresh_screen();
	while (1) {
		char c = read_key();
		switch (c) {
		case CTRL_KEY('q'):
			printf("goph70 exit.\n");
			editor_refresh_screen();
			reset_terminal();
			exit(0);
			break;
		default:
			if (iscntrl(c)) {
				printf("%d\n", c);
			} else {
				printf("(%d, %c)\n", c, c);
			}
			fflush(stdout); // off buffering and emidiatly print the key
		}
	}
	return 0;
}
