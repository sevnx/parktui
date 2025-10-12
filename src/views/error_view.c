#include "error_view.h"

#include <ncurses.h>
#include <string.h>

#include "../utils/math.h"
#include "../ui/text.h"

static const char* window_title = "Error";

void error_view_init(ErrorTermSizeView* view, const char* message) {
    BorderConfig border_config;
    border_config_init(&border_config, 1, TERM_COLOR_RED);
    window_init(
      &view->window, SCREEN_SIZE, (ParkTuiPosition){ .x = 0, .y = 0 }, border_config, window_title);
    int message_length = MIN(strlen(message), ERROR_VIEW_MESSAGE_MAX_LENGTH - 1);
    strncpy(view->message, message, message_length);
    view->message[message_length] = '\0';
}

void error_view_draw(void* view_ptr) {
    ErrorTermSizeView* view = (ErrorTermSizeView*)view_ptr;
    window_draw(&view->window);

    TextConfig text_config = (TextConfig){ .vertical_position = TEXT_VERTICAL_CENTER,
                                           .alignment = TEXT_LINE_CENTERED,
                                           .absolute = { .x = 0, .y = 0 } };
    text_draw(&view->window, &text_config, "%s", view->message);
}

void error_view_redraw(void* view_ptr) {
    (void)view_ptr;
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
