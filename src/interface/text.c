#include "text.h"

#include <assert.h>
#include <stdlib.h>
#include <string.h>

void window_draw_text(ParkTuiWindow* window, TextConfig* config, const char* text, ...) {
    assert(window != NULL);
    assert(text != NULL);
    assert(config != NULL);

    int x = 0;
    int y = 0;

    va_list args;
    va_start(args, text);

    va_list args_copy;
    va_copy(args_copy, args);
    int formatted_length = vsnprintf(NULL, 0, text, args_copy);
    va_end(args_copy);

    char* formatted_text = malloc((size_t)(formatted_length + 1));
    assert(formatted_text != NULL);
    vsnprintf(formatted_text, (size_t)(formatted_length + 1), text, args);

    switch (config->vertical_position) {
        case TEXT_VERTICAL_ABSOLUTE:
            y = config->absolute.y;
            break;
        case TEXT_VERTICAL_TOP:
            y = 0;
            break;
        case TEXT_VERTICAL_CENTER:
            y = window->content_size.height / 2;
            break;
        case TEXT_VERTICAL_BOTTOM:
            y = window->content_size.height - 1;
            break;
    }

    switch (config->alignment) {
        case TEXT_LINE_CENTERED:
            x = (window->content_size.width) / 2 - strlen(formatted_text) / 2;
            break;
        case TEXT_LINE_LEFT:
            x = 0;
            break;
        case TEXT_LINE_RIGHT:
            x = window->content_size.width - strlen(formatted_text);
            break;
        case TEXT_LINE_ABSOLUTE:
            x = config->absolute.x;
            break;
    }

    assert(x >= 0);
    assert(y >= 0);
    assert(x < window->content_size.width);
    assert(y < window->content_size.height);

    mvwprintw(window->content_win, y, x, "%s", formatted_text);
    va_end(args);
    free(formatted_text);
    wrefresh(window->content_win);
}
