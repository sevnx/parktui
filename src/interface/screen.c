#include "screen.h"

#include <assert.h>
#include <ncurses.h>
#include <stddef.h>

void init_screen(ParkTuiScreen* screen,
                 ScreenKind screen_kind,
                 void* screen_ptr,
                 void (*cleanup_screen)(void* screen_ptr),
                 void (*draw_screen)(void* screen_ptr),
                 void (*handle_input)(void* screen_ptr, Action* action, int ch)) {
    assert(screen != NULL);

    screen->screen_kind = screen_kind;
    screen->screen_ptr = screen_ptr;
    screen->cleanup_screen = cleanup_screen;
    screen->draw_screen = draw_screen;
    screen->handle_input = handle_input;
}

void draw_screen(ParkTuiScreen* screen) {
    assert(screen != NULL);

    clear();
    refresh();
    screen->draw_screen(screen->screen_ptr);
    refresh();
}
