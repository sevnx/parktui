#include "text.h"

#include "../alloc/arena.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>

void text_draw(
  Arena* arena, const ParkTuiWindow* window, TextConfig* config, const char* text, ...) {
    assert(arena != NULL);
    assert(window != NULL);
    assert(text != NULL);
    assert(config != NULL);

    ArenaSnapshotSize snapshot = arena_snapshot(arena);

    int x = 0;
    int y = 0;

    va_list args;
    va_start(args, text);

    va_list args_copy;
    va_copy(args_copy, args);
    int formatted_length = vsnprintf(NULL, 0, text, args_copy);
    if (formatted_length < 0) {
        fprintf(stderr, "Failed to format text: %s\n", text);
        exit(EXIT_FAILURE);
    }
    va_end(args_copy);

    char* formatted_text = arena_alloc(arena, (size_t)(formatted_length + 1));
    if (formatted_text == NULL) {
        fprintf(stderr, "Failed to allocate formatted text\n");
        exit(EXIT_FAILURE);
    }
    vsnprintf(formatted_text, (size_t)(formatted_length + 1), text, args);
    va_end(args);

    switch (config->vertical_alignment) {
        case TEXT_VERTICAL_ABSOLUTE:
            y = config->absolute.y;
            break;
        case TEXT_VERTICAL_TOP:
            y = 0;
            break;
        case TEXT_VERTICAL_CENTER:
            y = window->content_win.size.height / 2;
            break;
        case TEXT_VERTICAL_BOTTOM:
            y = window->content_win.size.height - 1;
            break;
    }

    switch (config->horizontal_alignment) {
        case TEXT_HORIZONTAL_CENTER:
            x = (window->content_win.size.width) / 2 - strlen(formatted_text) / 2;
            break;
        case TEXT_HORIZONTAL_LEFT:
            x = 0;
            break;
        case TEXT_HORIZONTAL_RIGHT:
            x = window->content_win.size.width - strlen(formatted_text);
            break;
        case TEXT_HORIZONTAL_ABSOLUTE:
            x = config->absolute.x;
            break;
    }

    if (x < 0) {
        x = 0;
    }
    if (y < 0) {
        y = 0;
    }
    if (x >= window->content_win.size.width) {
        x = window->content_win.size.width - 1;
    }
    if (y >= window->content_win.size.height) {
        y = window->content_win.size.height - 1;
    }

    mvwprintw(window->content_win.win, y, x, "%s", formatted_text);
    arena_restore(arena, snapshot);
    wrefresh(window->content_win.win);
}
