#include "terminal.h"

#include "lib/ncurses/ncurses_portable.h"
#include <locale.h>
#include <stdlib.h>
#include <string.h>

static void init_color_pairs() {
    init_pair(TERM_COLOR_RED, COLOR_RED, -1);
    init_pair(TERM_COLOR_GREEN, COLOR_GREEN, -1);
    init_pair(TERM_COLOR_BLUE, COLOR_BLUE, -1);
    init_pair(TERM_COLOR_YELLOW, COLOR_YELLOW, -1);
    init_pair(TERM_COLOR_CYAN, COLOR_CYAN, -1);
    init_pair(TERM_COLOR_MAGENTA, COLOR_MAGENTA, -1);
    init_pair(TERM_COLOR_WHITE, COLOR_WHITE, -1);
    init_pair(TERM_COLOR_BLACK, COLOR_BLACK, -1);
}

void setup_ncurses() {

    setlocale(LC_ALL, "");
    if (!strstr(setlocale(LC_CTYPE, NULL), "UTF-8")) {
        fprintf(stderr, "UTF-8 not supported\n");
        exit(EXIT_FAILURE);
    }

    WINDOW* scr = initscr();
    if (scr == NULL) {
        fprintf(stderr, "Error initializing ncurses\n");
        exit(EXIT_FAILURE);
    }

    if (!has_colors()) {
        fprintf(stderr, "Terminal does not support colors\n");
        exit(EXIT_FAILURE);
    }

    start_color();
    use_default_colors();
    init_color_pairs();
    set_escdelay(0);

    cbreak();
    noecho();
    keypad(stdscr, TRUE);
    curs_set(0);
}

void cleanup_ncurses() {
    endwin();
}
