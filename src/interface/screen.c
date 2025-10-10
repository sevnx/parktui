#include "screen.h"

#include <assert.h>
#include <ncurses.h>
#include <stddef.h>

void init_screen(ParkTuiScreen* screen,
                 ScreenKind screen_kind,
                 void* screen_ptr,
                 void (*cleanup_screen)(void* screen_ptr),
                 void (*initital_draw_screen)(void* screen_ptr),
                 void (*refresh_draw_screen)(void* screen_ptr),
                 void (*handle_input)(void* screen_ptr, Action* action, int ch)) {
    assert(screen != NULL);

    screen->screen_kind = screen_kind;
    screen->screen_ptr = screen_ptr;
    screen->cleanup_screen = cleanup_screen;
    screen->initital_draw_screen = initital_draw_screen;
    screen->refresh_draw_screen = refresh_draw_screen;
    screen->handle_input = handle_input;
}

void initial_draw_screen(ParkTuiScreen* screen) {
    assert(screen != NULL);

    clear();
    refresh();
    screen->initital_draw_screen(screen->screen_ptr);
    refresh();
}

void refresh_draw_screen(ParkTuiScreen* screen) {
    assert(screen != NULL);

    screen->refresh_draw_screen(screen->screen_ptr);
    refresh();
}
