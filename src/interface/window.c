#include "window.h"

#include <assert.h>
#include <ncurses.h>
#include <string.h>

#define MAX(a, b) ((a) > (b) ? (a) : (b))

void init_border_config(BorderConfig* border_config, int width, TermColor color) {
    border_config->width = width;
    border_config->color = color;
}

void init_window(ParkTuiWindow* window,
                 int height,
                 int width,
                 int start_y,
                 int start_x,
                 BorderConfig border_config,
                 const char* title,
                 const int title_length) {
    window->height = height;
    window->width = width;
    window->start_y = start_y;
    window->start_x = start_x;
    window->border_config = border_config;
    window->outer_win = newwin(height, width, start_y, start_x);
    
    window->content_win = derwin(window->outer_win,
                                 height - 2 * border_config.width,
                                 width - 2 * border_config.width,
                                 border_config.width,
                                 border_config.width);

    int length = MAX(strlen(title), WINDOW_TITLE_MAX_LENGTH - 1);
    strncpy(window->title, title, length);
    window->title[WINDOW_TITLE_MAX_LENGTH - 1] = '\0';
    
    window->border_config.color = border_config.color;
    window->border_config.width = border_config.width;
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
        mvwprintw(window->outer_win, 0, window->border_config.width, "[ %s ]", title);
        wattroff(window->outer_win, A_BOLD);
    }
    wrefresh(window->outer_win);
}

void draw_window(ParkTuiWindow* window) {
    if (window->border_config.width > 0) {
        draw_window_border(window, window->border_config.color, window->title);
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
