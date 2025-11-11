#include "window.h"
#include "terminal.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>

void window_init(ParkTuiWindow* window,
                 Arena* arena,
                 Size size,
                 Position position,
                 const wchar_t* title,
                 unsigned int max_childs,
                 bool has_border_padding) {
    window->outer_win.size = size;
    window->outer_win.position = position;
    window->outer_win.win = newwin(size.height, size.width, position.y, position.x);

    window->content_win.position =
      (Position){ .x = (has_border_padding) ? WINDOW_BORDER_WIDTH : 0,
                  .y = (has_border_padding) ? WINDOW_BORDER_WIDTH : 0 };
    window->content_win.size =
      (Size){ .width = size.width - (has_border_padding ? 2 * WINDOW_BORDER_WIDTH : 0),
              .height = size.height - (has_border_padding ? 2 * WINDOW_BORDER_WIDTH : 0) };
    window->content_win.win = derwin(window->outer_win.win,
                                     window->content_win.size.height,
                                     window->content_win.size.width,
                                     window->content_win.position.y,
                                     window->content_win.position.x);

    wcsncpy(window->title, title ? title : L"", WINDOW_TITLE_MAX_LENGTH - 1);
    window->title[WINDOW_TITLE_MAX_LENGTH - 1] = L'\0';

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
                      const wchar_t* title,
                      unsigned int max_childs,
                      bool has_border_padding) {
    if (parent->nb_child >= parent->max_childs) {
        return;
    }

    parent->childs[parent->nb_child] = arena_alloc(arena, sizeof(ParkTuiWindow));
    ParkTuiWindow* child = parent->childs[parent->nb_child];
    child->outer_win.size = size;
    child->outer_win.position = position;
    child->outer_win.win =
      derwin(parent->content_win.win, size.height, size.width, position.y, position.x);

    child->content_win.position = (Position){ .x = WINDOW_BORDER_WIDTH, .y = WINDOW_BORDER_WIDTH };
    child->content_win.size = (Size){ .width = size.width - 2 * WINDOW_BORDER_WIDTH,
                                      .height = size.height - 2 * WINDOW_BORDER_WIDTH };
    child->content_win.win = derwin(child->outer_win.win,
                                    child->content_win.size.height,
                                    child->content_win.size.width,
                                    child->content_win.position.y,
                                    child->content_win.position.x);

    wcsncpy(child->title, title ? title : L"", WINDOW_TITLE_MAX_LENGTH - 1);
    child->title[WINDOW_TITLE_MAX_LENGTH - 1] = L'\0';

    child->nb_child = 0;
    child->max_childs = max_childs;

    child->childs = arena_alloc(arena, sizeof(ParkTuiWindow*) * max_childs);
    for (int c = 0; c < max_childs; c++) {
        child->childs[c] = NULL;
    }
    child->has_border_padding = has_border_padding;
    parent->nb_child++;
}

void window_draw_border(const ParkTuiWindow* window, BorderConfig border_config) {
    assert(window->has_border_padding);
    if (border_config.color == TERM_COLOR_TRANSPARENT) {
        werase(window->outer_win.win);
        return;
    }
    wattron(window->outer_win.win, COLOR_PAIR(border_config.color));
    box(window->outer_win.win, 0, 0);
    wattroff(window->outer_win.win, COLOR_PAIR(border_config.color));

    if (wcslen(window->title) > 0) {
        wattron(window->outer_win.win, A_BOLD);
        wchar_t formatted_title[WINDOW_TITLE_MAX_LENGTH + 10];
        swprintf(
          formatted_title, sizeof(formatted_title) / sizeof(wchar_t), L"[ %ls ]", window->title);

        mvwaddwstr(window->outer_win.win, 0, WINDOW_BORDER_WIDTH, formatted_title);
        wattroff(window->outer_win.win, A_BOLD);
    }
    wnoutrefresh(window->outer_win.win);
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
    if (window->content_win.win != NULL) {
        delwin(window->content_win.win);
        window->content_win.win = NULL;
    }
    if (window->outer_win.win != NULL) {
        delwin(window->outer_win.win);
        window->outer_win.win = NULL;
    }
}
