#pragma once

typedef enum {
	TERM_COLOR_RED,
	TERM_COLOR_GREEN,
	TERM_COLOR_BLUE,
	TERM_COLOR_YELLOW,
	TERM_COLOR_CYAN,
	TERM_COLOR_MAGENTA,
	TERM_COLOR_WHITE,
} TermColor;

void setup_termcolor();

void setup_ncurses();

void cleanup_ncurses();
