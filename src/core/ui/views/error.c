#include "error.h"

#include "lib/ui/text.h"
#include <assert.h>
#include <ncursesw/ncurses.h>
#include <stdio.h>
#include <wchar.h>

static const wchar_t* window_title = L"Error";

void error_view_init_data(ErrorView* view, const wchar_t* message) {
    assert(view != NULL);

    const wchar_t* safe_message = (message != NULL) ? message : L"An unknown error occurred";
    wcsncpy(view->message, safe_message, ERROR_VIEW_MESSAGE_MAX_LENGTH - 1);
    view->message[ERROR_VIEW_MESSAGE_MAX_LENGTH - 1] = L'\0';
}

void error_view_init_windows(void* view_ptr, Arena* arena, Size screen_size) {
    ErrorView* view = (ErrorView*)view_ptr;
    window_init(
      &view->window, arena, screen_size, (Position){ .x = 0, .y = 0 }, window_title, 0, true);
}

void error_view_draw(void* view_ptr, Arena* frame) {
    const ErrorView* view = (ErrorView*)view_ptr;
    window_draw_border(&view->window, (BorderConfig){ .color = TERM_COLOR_RED });

    TextConfig text_config = (TextConfig){ .vertical_alignment = TEXT_VERTICAL_CENTER,
                                           .horizontal_alignment = TEXT_HORIZONTAL_CENTER,
                                           .absolute = { .x = 0, .y = 0 } };
    text_draw(frame, &view->window, &text_config, L"%ls", view->message);
}

void error_view_refresh(void* view_ptr, Arena* frame) {
    (void)view_ptr;
    (void)frame;
    return;
}

void error_view_cleanup_windows(void* view_ptr) {
    ErrorView* view = (ErrorView*)view_ptr;
    window_destroy(&view->window);
}

void error_view_handle_input(void* view_ptr, Action* action, bool* needs_redraw, int ch) {
    (void)view_ptr;
    (void)action;
    (void)needs_redraw;
    (void)ch;
}
