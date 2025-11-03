#include "error_view.h"

#include <assert.h>
#include <ncurses.h>
#include <stdio.h>

#include "lib/ui/text.h"

static const char* window_title = "Error";

void error_view_init_data(ErrorTermSizeView* view, const char* message) {
    assert(view != NULL);

    const char* safe_message = (message != NULL) ? message : "An unknown error occurred";
    snprintf(view->message, ERROR_VIEW_MESSAGE_MAX_LENGTH, "%s", safe_message);
}

void error_view_init_windows(void* view_ptr, Arena* arena, Size screen_size) {
    ErrorTermSizeView* view = (ErrorTermSizeView*)view_ptr;
    window_init(
      &view->window, arena, screen_size, (Position){ .x = 0, .y = 0 }, window_title, 0, true);
}

void error_view_draw(void* view_ptr, Arena* frame) {
    const ErrorTermSizeView* view = (ErrorTermSizeView*)view_ptr;
    window_draw_border(&view->window, (BorderConfig){ .color = TERM_COLOR_RED });

    TextConfig text_config = (TextConfig){ .vertical_alignment = TEXT_VERTICAL_CENTER,
                                           .horizontal_alignment = TEXT_HORIZONTAL_CENTER,
                                           .absolute = { .x = 0, .y = 0 } };
    text_draw(frame, &view->window, &text_config, "%s", view->message);
}

void error_view_refresh(void* view_ptr, Arena* frame) {
    (void)view_ptr;
    (void)frame;
    return;
}

void error_view_cleanup_windows(void* view_ptr) {
    ErrorTermSizeView* view = (ErrorTermSizeView*)view_ptr;
    window_destroy(&view->window);
}

void error_view_handle_input(void* view_ptr, Action* action, bool* needs_redraw, int ch) {
    (void)view_ptr;
    (void)action;
    (void)needs_redraw;
    (void)ch;
}
