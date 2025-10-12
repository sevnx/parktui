#include "error_view.h"

#include <ncurses.h>

#include "../ui/text.h"

static const char* window_title = "Error";

void error_term_size_view_init(ErrorTermSizeView* view,
                                 ParkTuiSize term_min_size,
                                 ParkTuiSize* current_size) {
    BorderConfig border_config;
    border_config_init(&border_config, 1, TERM_COLOR_RED);
    window_init(&view->window,
                *current_size,
                (ParkTuiPosition){ .x = 0, .y = 0 },
                border_config,
                window_title);
    view->term_min_size = term_min_size;
    view->current_size = current_size;
}

void error_term_size_view_draw(void* view_ptr) {
    ErrorTermSizeView* view = (ErrorTermSizeView*)view_ptr;
    window_draw(&view->window);

    TextConfig text_config = (TextConfig){ .vertical_position = TEXT_VERTICAL_CENTER,
                                           .alignment = TEXT_LINE_CENTERED,
                                           .absolute = { .x = 0, .y = 0 } };
    text_draw(&view->window,
                     &text_config,
                     "Terminal size (%dx%d) too small. Required size: (%dx%d)",
                     view->current_size->width,
                     view->current_size->height,
                     view->term_min_size.width,
                     view->term_min_size.height);
}

void error_term_size_view_redraw(void* view_ptr) {
    (void)view_ptr;
    return;
}

void error_term_size_view_cleanup(void* view_ptr) {
    ErrorTermSizeView* view = (ErrorTermSizeView*)view_ptr;
    window_destroy(&view->window);
}

void error_term_size_view_handle_input(void* view_ptr, Action* action, int ch) {
    // Nothing to handle
    (void)view_ptr;
    (void)action;
    (void)ch;
}
