#include "error_term_size_screen.h"

#include <ncurses.h>
#include <string.h>

#include "../screen_list.h"

static const char* window_title = "Error";

void init_error_term_size_screen(
  ErrorTermSizeScreen* screen, int term_min_x, int term_min_y, int* current_x, int* current_y) {
    BorderConfig border_config;
    init_border_config(&border_config, 1, TERM_COLOR_RED);
    init_window(&screen->window,
                *current_y,
                *current_x,
                0,
                0,
                border_config,
                window_title,
                strlen(window_title));
    screen->term_min_x = term_min_x;
    screen->term_min_y = term_min_y;
    screen->current_x = current_x;
    screen->current_y = current_y;
}

void initial_draw_error_term_size_screen(void* screen_ptr) {
    ErrorTermSizeScreen* screen = (ErrorTermSizeScreen*)screen_ptr;
    draw_window(&screen->window);
    mvwprintw(screen->window.content_win,
              0,
              0,
              "Terminal size (%dx%d) too small. Required size: (%dx%d)",
              *screen->current_x,
              *screen->current_y,
              screen->term_min_x,
              screen->term_min_y);
    wrefresh(screen->window.content_win);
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
            if (*screen->current_x >= screen->term_min_x &&
                *screen->current_y >= screen->term_min_y) {
                action->tag = ACTION_CHANGE_SCREEN;
                action->data.change_screen.screen = SCREEN_LAST_SELECTED;
            } else {
                cleanup_error_term_size_screen(screen_ptr);
                init_error_term_size_screen(screen,
                                            screen->term_min_x,
                                            screen->term_min_y,
                                            screen->current_x,
                                            screen->current_y);
            }
            break;
        default:
            break;
    }
}
