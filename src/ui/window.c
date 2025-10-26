#include "window.h"
#include "terminal.h"

#include <assert.h>
#include <ncurses.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

// TODO: Make content_win with padding or not
void window_init(ParkTuiWindow* window,
                 Arena* arena,
                 Size size,
                 Position position,
                 const char* title,
                 unsigned int max_childs,
                 bool has_border_padding) {
    window->outer_win.size = size;
    window->outer_win.position = position;
    window->outer_win.win = newwin(size.height, size.width, position.y, position.x);

    window->content_win.position =
      (Position){ .x = (has_border_padding) ? WINDOW_BORDER_WIDTH : 0,
                  .y = (has_border_padding) ? WINDOW_BORDER_WIDTH : 0 };
    window->content_win.size = (Size){ .width = size.width - 2 * WINDOW_BORDER_WIDTH,
                                       .height = size.height - 2 * WINDOW_BORDER_WIDTH };
    window->content_win.win = derwin(window->outer_win.win,
                                     window->content_win.size.height,
                                     window->content_win.size.width,
                                     window->content_win.position.y,
                                     window->content_win.position.x);

    snprintf(window->title, WINDOW_TITLE_MAX_LENGTH, "%s", title ? title : "");

    window->nb_child = 0;
    window->max_childs = max_childs;

    window->childs = arena_alloc(arena, sizeof(ParkTuiWindow*) * max_childs);
    for (int child = 0; child < max_childs; child++) {
        window->childs[child] = NULL;
    }
    window->has_border_padding = has_border_padding;
}
void window_add_child(ParkTuiWindow* parent,
                      Arena* arena,
                      Size size,
                      Position position,
                      const char* title,
                      unsigned int max_childs,
                      bool has_border_padding) {
    if (parent->nb_child > max_childs - 1) {
        return;
    }

    parent->childs[parent->nb_child] = arena_alloc(arena, sizeof(ParkTuiWindow));
    parent->childs[parent->nb_child]->outer_win.size = size;
    parent->childs[parent->nb_child]->outer_win.position = position;
    parent->childs[parent->nb_child]->outer_win.win =
      derwin(parent->content_win.win, size.height, size.width, position.y, position.x);

    parent->childs[parent->nb_child]->content_win.position =
      (Position){ .x = WINDOW_BORDER_WIDTH, .y = WINDOW_BORDER_WIDTH };
    parent->childs[parent->nb_child]->content_win.size =
      (Size){ .width = size.width - 2 * WINDOW_BORDER_WIDTH,
              .height = size.height - 2 * WINDOW_BORDER_WIDTH };
    parent->childs[parent->nb_child]->content_win.win =
      derwin(parent->childs[parent->nb_child]->outer_win.win,
             parent->childs[parent->nb_child]->content_win.size.height,
             parent->childs[parent->nb_child]->content_win.size.width,
             parent->childs[parent->nb_child]->content_win.position.y,
             parent->childs[parent->nb_child]->content_win.position.x);

    snprintf(
      parent->childs[parent->nb_child]->title, WINDOW_TITLE_MAX_LENGTH, "%s", title ? title : "");

    parent->childs[parent->nb_child]->nb_child = 0;
    parent->childs[parent->nb_child]->max_childs = max_childs;

    parent->childs[parent->nb_child]->childs =
      arena_alloc(arena, sizeof(ParkTuiWindow*) * max_childs);
    for (int child = 0; child < max_childs; child++) {
        parent->childs[parent->nb_child]->childs[child] = NULL;
    }
    parent->childs[parent->nb_child]->has_border_padding = has_border_padding;
    parent->nb_child++;
}

void window_draw_border(const ParkTuiWindow* window, BorderConfig border_config) {
    if (window->has_border_padding) {
        wclear(window->outer_win.win);
        if (border_config.color == TERM_COLOR_TRANSPARENT) {
            return;
        }
        wattron(window->outer_win.win, COLOR_PAIR(border_config.color));
        box(window->outer_win.win, 0, 0);
        wattroff(window->outer_win.win, COLOR_PAIR(border_config.color));

        if (strlen(window->title) > 0) {
            wattron(window->outer_win.win, A_BOLD);
            mvwprintw(window->outer_win.win, 0, WINDOW_BORDER_WIDTH, "[ %s ]", window->title);
            wattroff(window->outer_win.win, A_BOLD);
        }
        wrefresh(window->outer_win.win);
    }
}

void window_delete(ParkTuiWindow* window) {

    if (window->content_win.win != NULL) {
        wclear(window->content_win.win);
        wrefresh(window->content_win.win);
        delwin(window->content_win.win);
        window->content_win.win = NULL;
    }
    if (window->outer_win.win != NULL) {
        wclear(window->outer_win.win);
        wrefresh(window->outer_win.win);
        delwin(window->outer_win.win);
        window->outer_win.win = NULL;
    }
}

void window_destroy(ParkTuiWindow* window) {
    if (window == NULL) {
        return;
    }

    // Free childs
    for (int child = 0; child < window->nb_child; child++) {
        // /!\ Use Recursive for simplicity.
        // be carrefull because it may cause StackOverflow issue
        window_destroy(window->childs[child]);
        window->childs[child] = NULL;
    }
    window->nb_child = 0;

    // Delete root
    window_delete(window);
}
