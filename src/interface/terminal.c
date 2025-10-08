#include "terminal.h"

#include <ncurses.h>
#include <stdlib.h>

void init_color_pairs() {
    init_pair(1, COLOR_RED, -1);
    init_pair(2, COLOR_GREEN, -1);
    init_pair(3, COLOR_BLUE, -1);
    init_pair(4, COLOR_YELLOW, -1);
    init_pair(5, COLOR_CYAN, -1);
    init_pair(6, COLOR_MAGENTA, -1);
    init_pair(7, COLOR_WHITE, -1);
}

void setup_ncurses() {
    WINDOW* scr = initscr();
    if (scr == NULL) {
        fprintf(stderr, "Error initializing ncurses\n");
        exit(EXIT_FAILURE);
    }

    if (has_colors()) {
        start_color();
        use_default_colors();
        init_color_pairs();
    }
    cbreak();
    noecho();
    keypad(stdscr, TRUE);
    curs_set(0);
    wtimeout(stdscr, 1000);
}

void cleanup_ncurses() {
    endwin();
}
