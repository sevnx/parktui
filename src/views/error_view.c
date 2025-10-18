#include "error_view.h"

#include <ncurses.h>
#include <stdio.h>

#include "../ui/text.h"

static const char* window_title = "Error";

void error_view_init(ErrorTermSizeView* view, Size size, const char* message) {
    window_init(&view->window,
                size,
                (Position){ .x = 0, .y = 0 },
                (BorderConfig){ .has_border = true, .color = TERM_COLOR_RED },
                window_title);
    const char* safe_message = (message != NULL) ? message : "An unknown error occurred";
    snprintf(view->message, ERROR_VIEW_MESSAGE_MAX_LENGTH, "%s", safe_message);
}

void error_view_draw(Arena* arena, const void* view_ptr) {
    const ErrorTermSizeView* view = (ErrorTermSizeView*)view_ptr;
    window_draw(&view->window);

    TextConfig text_config = (TextConfig){ .vertical_alignment = TEXT_VERTICAL_CENTER,
                                           .horizontal_alignment = TEXT_HORIZONTAL_CENTER,
                                           .absolute = { .x = 0, .y = 0 } };
    text_draw(arena, &view->window, &text_config, "%s", view->message);
}

void error_view_redraw(Arena* arena, const void* view_ptr) {
    (void)view_ptr;
    (void)arena;
    return;
}

void error_view_cleanup(void* view_ptr) {
    ErrorTermSizeView* view = (ErrorTermSizeView*)view_ptr;
    window_destroy(&view->window);
}

void error_view_handle_input(void* view_ptr, Action* action, bool* needs_redraw, int ch) {
    // Nothing to handle
    (void)view_ptr;
    (void)action;
    (void)needs_redraw;
    (void)ch;
}
