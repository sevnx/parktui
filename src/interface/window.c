#include "window.h"

#include <assert.h>
#include <ncurses.h>
#include <string.h>

#include "../utils/math.h"

void init_border_config(BorderConfig* border_config, int width, TermColor color) {
    border_config->width = width;
    border_config->color = color;
}

void init_window(ParkTuiWindow* window,
                 ParkTuiSize size,
                 ParkTuiPosition position,
                 BorderConfig border_config,
                 const char* title,
                 const int title_length) {
    window->size = size;
    window->position = position;
    window->border_config = border_config;
    window->content_size = (ParkTuiSize){ .width = size.width - 2 * border_config.width,
                                          .height = size.height - 2 * border_config.width };
    window->outer_win = newwin(size.height, size.width, position.y, position.x);

    window->content_win = derwin(window->outer_win,
                                 size.height - 2 * border_config.width,
                                 size.width - 2 * border_config.width,
                                 border_config.width,
                                 border_config.width);

    int length = MIN(strlen(title), WINDOW_TITLE_MAX_LENGTH - 1);
    strncpy(window->title, title, length);
    window->title[WINDOW_TITLE_MAX_LENGTH - 1] = '\0';

    window->border_config.color = border_config.color;
    window->border_config.width = border_config.width;
}

void draw_window(ParkTuiWindow* window) {
    if (window->border_config.width > 0) {
        wattron(window->outer_win, COLOR_PAIR(window->border_config.color));
        box(window->outer_win, 0, 0);
        wattroff(window->outer_win, COLOR_PAIR(window->border_config.color));

        if (strlen(window->title) > 0) {
            wattron(window->outer_win, A_BOLD);
            mvwprintw(window->outer_win, 0, window->border_config.width, "[ %s ]", window->title);
            wattroff(window->outer_win, A_BOLD);
        }
        wrefresh(window->outer_win);
    }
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
