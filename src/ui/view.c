#include "view.h"

#include <assert.h>
#include <ncurses.h>
#include <stddef.h>

void view_init(ParkTuiView* view,
               ViewKind screen_kind,
               void* view_ptr,
               void (*cleanup)(void* view_ptr),
               void (*draw)(const void* view_ptr),
               void (*redraw)(const void* view_ptr),
               void (*handle_input)(void* view_ptr, Action* action, bool* needs_redraw, int ch)) {
    assert(view != NULL);

    view->screen_kind = screen_kind;
    view->view_ptr = view_ptr;
    view->cleanup = cleanup;
    view->draw = draw;
    view->redraw = redraw;
    view->handle_input = handle_input;
    view->needs_redraw = false;
}

void view_draw(const ParkTuiView* view) {
    assert(view != NULL);

    clear();
    refresh();

    view->draw(view->view_ptr);
}

void view_redraw(const ParkTuiView* view) {
    assert(view != NULL);

    view->redraw(view->view_ptr);
}
