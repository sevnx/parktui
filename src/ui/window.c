#include "window.h"

#include <assert.h>
#include <ncurses.h>
#include <string.h>

#include "../utils/math.h"

void window_init(ParkTuiWindow* window,
                 Size size,
                 Position position,
                 BorderConfig border_config,
                 const char* title) {
    window->size = size;
    window->position = position;
    window->border_config = border_config;
    window->content_size = (Size){ .width = size.width - 2 * WINDOW_BORDER_WIDTH,
                                   .height = size.height - 2 * WINDOW_BORDER_WIDTH };
    window->outer_win = newwin(size.height, size.width, position.y, position.x);

    window->content_win = derwin(window->outer_win,
                                 size.height - 2 * WINDOW_BORDER_WIDTH,
                                 size.width - 2 * WINDOW_BORDER_WIDTH,
                                 WINDOW_BORDER_WIDTH,
                                 WINDOW_BORDER_WIDTH);

    int length = MIN(strlen(title), WINDOW_TITLE_MAX_LENGTH);
    strncpy(window->title, title, length);
    window->title[length] = '\0';

    window->border_config.has_border = border_config.has_border;
    window->border_config.color = border_config.color;
}

void window_draw(const ParkTuiWindow* window) {
    if (window->border_config.has_border) {
        assert(window->border_config.color != TERM_COLOR_UNUSED);
        
        wattron(window->outer_win, COLOR_PAIR(window->border_config.color));
        box(window->outer_win, 0, 0);
        wattroff(window->outer_win, COLOR_PAIR(window->border_config.color));

        if (strlen(window->title) > 0) {
            wattron(window->outer_win, A_BOLD);
            mvwprintw(window->outer_win, 0, WINDOW_BORDER_WIDTH, "[ %s ]", window->title);
            wattroff(window->outer_win, A_BOLD);
        }
        wrefresh(window->outer_win);
    }
}

void window_destroy(ParkTuiWindow* window) {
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
