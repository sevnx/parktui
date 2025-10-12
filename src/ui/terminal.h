#pragma once

typedef enum {
    TERM_COLOR_RED = 1,
    TERM_COLOR_GREEN,
    TERM_COLOR_BLUE,
    TERM_COLOR_YELLOW,
    TERM_COLOR_CYAN,
    TERM_COLOR_MAGENTA,
    TERM_COLOR_WHITE,
} TermColor;

/**
 * Initializes ncurses and color pairs
 */
void setup_ncurses();

/**
 * Cleans up ncurses
 */
void cleanup_ncurses();
