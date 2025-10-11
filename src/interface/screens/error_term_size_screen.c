#include "error_term_size_screen.h"

#include <ncurses.h>
#include <string.h>

#include "../layout_utils.h"
#include "../screen_list.h"
#include "../text.h"

static const char* window_title = "Error";

void init_error_term_size_screen(ErrorTermSizeScreen* screen,
                                 ParkTuiSize term_min_size,
                                 ParkTuiSize* current_size) {
    BorderConfig border_config;
    init_border_config(&border_config, 1, TERM_COLOR_RED);
    init_window(&screen->window,
                *current_size,
                (ParkTuiPosition){ .x = 0, .y = 0 },
                border_config,
                window_title,
                strlen(window_title));
    screen->term_min_size = term_min_size;
    screen->current_size = current_size;
}

void initial_draw_error_term_size_screen(void* screen_ptr) {
    ErrorTermSizeScreen* screen = (ErrorTermSizeScreen*)screen_ptr;
    draw_window(&screen->window);

    TextConfig text_config = (TextConfig){ .vertical_position = TEXT_VERTICAL_CENTER,
                                           .alignment = TEXT_LINE_CENTERED,
                                           .absolute = { .x = -1, .y = -1 } };
    window_draw_text(&screen->window,
                     &text_config,
                     "Terminal size (%dx%d) too small. Required size: (%dx%d)",
                     screen->current_size->width,
                     screen->current_size->height,
                     screen->term_min_size.width,
                     screen->term_min_size.height);
}

void refresh_draw_error_term_size_screen(void* screen_ptr) {
    (void)screen_ptr;
    return;
}

void cleanup_error_term_size_screen(void* screen_ptr) {
    ErrorTermSizeScreen* screen = (ErrorTermSizeScreen*)screen_ptr;
    destroy_window(&screen->window);
}

void handle_error_term_size_screen_input(void* screen_ptr, Action* action, int ch) {
    ErrorTermSizeScreen* screen = (ErrorTermSizeScreen*)screen_ptr;
    switch (ch) {
        case KEY_RESIZE:
            if (size_can_fit_in(*screen->current_size, screen->term_min_size)) {

                action->tag = ACTION_CHANGE_SCREEN;
                action->data.change_screen.screen = SCREEN_LAST_SELECTED;
            } else {
                cleanup_error_term_size_screen(screen_ptr);
                init_error_term_size_screen(screen, screen->term_min_size, screen->current_size);
            }
            break;
        default:
            break;
    }
}
