#include "view.h"

#include "lib/error/unwrap.h"
#include "lib/ncurses/ncurses_portable.h"
#include <assert.h>
#include <curses.h>
#include <stddef.h>

void parktui_view_init(ParkTuiView* view,
                       ViewKind screen_kind,
                       void* view_ptr,
                       ViewCleanupWindowsCallback view_cleanup_windows,
                       ViewInitWindowsCallback view_init_windows,
                       ViewDrawCallback view_draw,
                       ViewRefreshCallback view_refresh,
                       ViewHandleInputCallback view_handle_input) {
    assert(view != NULL);
    assert(view_ptr != NULL);
    assert(view_cleanup_windows != NULL);
    assert(view_init_windows != NULL);
    assert(view_draw != NULL);
    assert(view_refresh != NULL);
    assert(view_handle_input != NULL);

    view->screen_kind = screen_kind;
    view->view_ptr = view_ptr;
    view->view_cleanup_windows = view_cleanup_windows;
    view->view_init_windows = view_init_windows;
    view->view_draw = view_draw;
    view->view_refresh = view_refresh;
    view->view_handle_input = view_handle_input;
}

void parktui_view_draw(Arena* frame, const ParkTuiView* view) {
    assert(view != NULL);

    UNWRAP_RESULT(clear());
    UNWRAP_RESULT(refresh());

    view->view_draw(view->view_ptr, frame);
    view->view_refresh(view->view_ptr, frame);

    UNWRAP_RESULT(doupdate());
}

void parktui_view_refresh(Arena* frame, const ParkTuiView* view) {
    assert(view != NULL && view->view_refresh != NULL);

    view->view_refresh(view->view_ptr, frame);
    UNWRAP_RESULT(doupdate());
}

void parktui_view_cleanup(ParkTuiView* view) {
    assert(view != NULL);

    view->view_cleanup_windows(view->view_ptr);
    view->view_ptr = NULL;
    view->view_cleanup_windows = NULL;
    view->view_draw = NULL;
    view->view_init_windows = NULL;
    view->view_refresh = NULL;
    view->view_handle_input = NULL;

    view->screen_kind = SCREEN_NONE;
}
