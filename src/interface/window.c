#include "window.h"

#include <assert.h>
#include <ncurses.h>
#include <string.h>

void init_window(ParkTuiWindow* window,
                 int height,
                 int width,
                 int start_y,
                 int start_x,
                 int border_width,
                 const char* title,
                 const int title_length,
                 TermColor color) {
    window->height = height;
    window->width = width;
    window->start_y = start_y;
    window->start_x = start_x;
    window->border_width = border_width;
    window->outer_win = newwin(height, width, start_y, start_x);
    window->content_win = derwin(window->outer_win,
                                 height - 2 * border_width,
                                 width - 2 * border_width,
                                 border_width,
                                 border_width);
    strncpy(window->title, title, WINDOW_TITLE_MAX_LENGTH - 1);
    if (title_length > WINDOW_TITLE_MAX_LENGTH - 1) {
        window->title[WINDOW_TITLE_MAX_LENGTH - 1] = '\0';
    }
    window->color = color;
}

void draw_window_border(ParkTuiWindow* window, TermColor color, const char* title) {
    if (has_colors()) {
        wattron(window->outer_win, COLOR_PAIR(color));
    }
    box(window->outer_win, 0, 0);
    if (has_colors()) {
        wattroff(window->outer_win, COLOR_PAIR(color));
    }

    if (title != NULL && strlen(title) > 0) {
        wattron(window->outer_win, A_BOLD);
        mvwprintw(window->outer_win, 0, window->border_width, "[ %s ]", title);
        wattroff(window->outer_win, A_BOLD);
    }
    wrefresh(window->outer_win);
}

void draw_window(ParkTuiWindow* window) {
    if (window->border_width > 0) {
        draw_window_border(window, window->color, window->title);
        wrefresh(window->outer_win);
    }
    wrefresh(window->content_win);
}

void destroy_window(ParkTuiWindow* window) {
    if (window->content_win != NULL) {
        wclear(window->content_win);
        wrefresh(window->content_win);
        delwin(window->content_win);
        window->content_win = NULL;
    }
    if (window->outer_win != NULL) {
        wclear(window->outer_win);
        wrefresh(window->outer_win);
        delwin(window->outer_win);
        window->outer_win = NULL;
    }
}
