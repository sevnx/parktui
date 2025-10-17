#include "view.h"

#include <assert.h>
#include <ncurses.h>
#include <stddef.h>

void view_init(ParkTuiView* view,
               ViewKind screen_kind,
               void* view_ptr,
               void (*cleanup)(void* view_ptr),
               void (*draw)(Arena* frame, const void* view_ptr),
               void (*redraw)(Arena* frame, const void* view_ptr),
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

void view_draw(Arena* frame, const ParkTuiView* view) {
    assert(view != NULL);

    clear();
    refresh();

    view->draw(frame, view->view_ptr);
}

void view_redraw(Arena* frame, const ParkTuiView* view) {
    assert(view != NULL);

    view->redraw(frame, view->view_ptr);
}

void view_cleanup(ParkTuiView* view) {
    assert(view != NULL);

    view->cleanup(view->view_ptr);
    view->view_ptr = NULL;
    view->cleanup = NULL;
    view->draw = NULL;
    view->redraw = NULL;
    view->handle_input = NULL;
    view->needs_redraw = false;
}
