#include <ncurses.h>

#include "terminal.h"

void setup_termcolor()
{
	if (has_colors()) {
		start_color();
		init_pair(1, COLOR_RED, -1);
		init_pair(2, COLOR_GREEN, -1);
		init_pair(3, COLOR_BLUE, -1);
		init_pair(4, COLOR_YELLOW, -1);
		init_pair(5, COLOR_CYAN, -1);
		init_pair(6, COLOR_MAGENTA, -1);
		init_pair(7, COLOR_WHITE, -1);
	}
}

void setup_ncurses()
{
	initscr();
	use_default_colors();
	cbreak();
	noecho();
	keypad(stdscr, TRUE);
	curs_set(0);
	timeout(1000);
	setup_termcolor();
}

void cleanup_ncurses()
{
	endwin();
}