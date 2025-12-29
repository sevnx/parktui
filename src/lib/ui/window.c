#include "window.h"
#include "lib/error/unwrap.h"
#include "terminal.h"
#include <assert.h>
#include <stdint.h>
#include <wchar.h>

void window_init_content_window(ParkTuiWindow* window, bool has_border_padding);
void window_init_childs(ParkTuiWindow* window, Arena* arena, uint8_t max_childs);
void window_init_set_title(ParkTuiWindow* window, const wchar_t* title);

void window_init(ParkTuiWindow* window,
                 Arena* arena,
                 Size size,
                 Position position,
                 const wchar_t* title,
                 uint8_t max_childs,
                 bool has_border_padding) {
    window->outer_win.size = size;
    window->outer_win.position = position;
    window->outer_win.win = UNWRAP_PTR(newwin(size.height, size.width, position.y, position.x));

    window_init_content_window(window, has_border_padding);
    window_init_childs(window, arena, max_childs);
    window_init_set_title(window, title);
}
void window_add_child(ParkTuiWindow* parent,
                      Arena* arena,
                      Size size,
                      Position position,
                      const wchar_t* title,
                      uint8_t max_childs,
                      bool has_border_padding) {
    if (parent->nb_child >= parent->max_childs) {
        return;
    }

    window_set_child(
      parent, arena, parent->nb_child, size, position, title, max_childs, has_border_padding);

    parent->nb_child++;
}

void window_set_child(ParkTuiWindow* parent,
                      Arena* arena,
                      uint8_t index,
                      Size size,
                      Position position,
                      const wchar_t* title,
                      uint8_t max_childs,
                      bool has_border_padding) {
    if (parent->childs[index] == NULL) {
        parent->childs[index] = arena_alloc(arena, sizeof(ParkTuiWindow));
    }
    ParkTuiWindow* child = parent->childs[index];
    child->outer_win.size = size;
    child->outer_win.position = position;
    child->outer_win.win =
      UNWRAP_PTR(derwin(parent->content_win.win, size.height, size.width, position.y, position.x));

    window_init_content_window(child, has_border_padding);
    window_init_set_title(child, title);
    window_init_childs(child, arena, max_childs);
}

void window_draw_border(const ParkTuiWindow* window, BorderConfig border_config) {
    assert(window->has_border_padding);
    if (border_config.color == TERM_COLOR_TRANSPARENT) {
        UNWRAP_RESULT(werase(window->outer_win.win));
        return;
    }
    UNWRAP_RESULT(wattron(window->outer_win.win, COLOR_PAIR(border_config.color)));
    UNWRAP_RESULT(box(window->outer_win.win, 0, 0));
    UNWRAP_RESULT(wattroff(window->outer_win.win, COLOR_PAIR(border_config.color)));

    if (wcslen(window->title) > 0) {
        UNWRAP_RESULT(wattron(window->outer_win.win, A_BOLD));
        UNWRAP_RESULT(mvwaddwstr(window->outer_win.win, 0, WINDOW_BORDER_WIDTH, L"[ "));
        UNWRAP_RESULT(waddwstr(window->outer_win.win, window->title));
        UNWRAP_RESULT(waddwstr(window->outer_win.win, L" ]"));
        UNWRAP_RESULT(wattroff(window->outer_win.win, A_BOLD));
    }
    UNWRAP_RESULT(wnoutrefresh(window->outer_win.win));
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
        UNWRAP_RESULT(delwin(window->content_win.win));
        window->content_win.win = NULL;
    }
    if (window->outer_win.win != NULL) {
        UNWRAP_RESULT(delwin(window->outer_win.win));
        window->outer_win.win = NULL;
    }
}

void window_init_content_window(ParkTuiWindow* window, bool has_border_padding) {
    window->has_border_padding = has_border_padding;
    window->content_win.position =
      (Position){ .x = (has_border_padding) ? WINDOW_BORDER_WIDTH : 0,
                  .y = (has_border_padding) ? WINDOW_BORDER_WIDTH : 0 };
    window->content_win.size =
      (Size){ .width = (uint16_t)(window->outer_win.size.width -
                                  (has_border_padding ? 2 * WINDOW_BORDER_WIDTH : 0)),
              .height = (uint16_t)(window->outer_win.size.height -
                                   (has_border_padding ? 2 * WINDOW_BORDER_WIDTH : 0)) };

    window->content_win.win = UNWRAP_PTR(derwin(window->outer_win.win,
                                                window->content_win.size.height,
                                                window->content_win.size.width,
                                                window->content_win.position.y,
                                                window->content_win.position.x));
}

void window_init_childs(ParkTuiWindow* window, Arena* arena, uint8_t max_childs) {
    window->childs = arena_alloc(arena, sizeof(ParkTuiWindow*) * max_childs);
    window->max_childs = max_childs;
    window->nb_child = 0;
    for (int child = 0; child < max_childs; child++) {
        window->childs[child] = NULL;
    }
}

void window_init_set_title(ParkTuiWindow* window, const wchar_t* title) {
    wcsncpy(window->title, title ? title : L"", WINDOW_TITLE_MAX_LENGTH - 1);
    window->title[WINDOW_TITLE_MAX_LENGTH - 1] = L'\0';
}
