#include "ui_handler.h"
#include "core/ui/view_list.h"
#include "core/ui/views/error_view.h"
#include "core/ui/views/game_view.h"
#include "core/ui/views/welcome_view.h"
#include "lib/alloc/arena.h"
#include "lib/ui/layout_utils.h"
#include <assert.h>

typedef struct {
    void (*view_cleanup_windows)(void* view_ptr);
    void (*view_init_windows)(void* view_ptr, Arena* arena, Size screen_size);
    void (*view_draw)(void* view_ptr, Arena* frame);
    void (*view_refresh)(void* view_ptr, Arena* frame);
    void (*view_handle_input)(void* view_ptr, Action* action, bool* needs_redraw, int ch);
} ViewCallbacks;

static const ViewCallbacks view_callbacks[] = {
    [SCREEN_GAME] = {
        .view_cleanup_windows = game_view_cleanup_windows,
        .view_init_windows = game_view_init_windows,
        .view_draw = game_view_draw,
        .view_refresh = game_view_refresh,
        .view_handle_input = game_view_handle_input,
    },
    [SCREEN_WELCOME] = {
        .view_cleanup_windows = welcome_view_cleanup_windows,
        .view_init_windows = welcome_view_init_windows,
        .view_draw = welcome_view_draw,
        .view_refresh = welcome_view_refresh,
        .view_handle_input = welcome_view_handle_input,
    },
    [SCREEN_ERROR_TERM_SIZE] = {
        .view_cleanup_windows = error_view_cleanup_windows,
        .view_init_windows = error_view_init_windows,
        .view_draw = error_view_draw,
        .view_refresh = error_view_refresh,
        .view_handle_input = error_view_handle_input,
    },
    [SCREEN_NONE] = {
        .view_cleanup_windows = NULL,
        .view_init_windows = NULL,
        .view_draw = NULL,
        .view_refresh = NULL,
        .view_handle_input = NULL,
    },
};

void ui_init(UIHandler* handler, Arena* ui_arena, Arena* frame_arena) {
    assert(handler != NULL);
    assert(ui_arena != NULL);
    assert(frame_arena != NULL);

    handler->ui_arena = ui_arena;
    handler->frame_arena = frame_arena;
    handler->needs_refresh = false;
    handler->term_size = (Size){ .width = 0, .height = 0 };
    view_stack_init(&handler->view_stack);
}

void ui_set_base(UIHandler* handler, void* view_ptr, ViewKind screen_kind) {
    assert(handler != NULL);
    assert(view_ptr != NULL);
    assert(screen_kind != SCREEN_NONE);

    ViewCallbacks callbacks = view_callbacks[screen_kind];
    view_stack_set_base(&handler->view_stack,
                        handler->ui_arena,
                        screen_kind,
                        view_ptr,
                        callbacks.view_cleanup_windows,
                        callbacks.view_init_windows,
                        callbacks.view_draw,
                        callbacks.view_refresh,
                        callbacks.view_handle_input);

    callbacks.view_init_windows(view_ptr, handler->ui_arena, handler->term_size);
}

void ui_push_overlay(UIHandler* handler, void* view_ptr, ViewKind screen_kind) {
    assert(handler != NULL);
    assert(view_ptr != NULL);
    assert(screen_kind != SCREEN_NONE);

    ViewCallbacks callbacks = view_callbacks[screen_kind];
    view_stack_push_overlay(&handler->view_stack,
                            handler->ui_arena,
                            screen_kind,
                            view_ptr,
                            callbacks.view_cleanup_windows,
                            callbacks.view_init_windows,
                            callbacks.view_draw,
                            callbacks.view_refresh,
                            callbacks.view_handle_input);

    callbacks.view_init_windows(view_ptr, handler->ui_arena, handler->term_size);
}

void ui_draw(UIHandler* handler) {
    assert(handler != NULL);

    view_draw(
      handler->frame_arena, view_stack_get_current_view(&handler->view_stack), handler->term_size);
    arena_clear(handler->frame_arena);
}

void ui_try_refresh(UIHandler* handler) {
    assert(handler != NULL);

    if (handler->needs_refresh) {
        view_refresh(handler->frame_arena, view_stack_get_current_view(&handler->view_stack));
        handler->needs_refresh = false;
    }
}

void ui_request_refresh(UIHandler* handler) {
    assert(handler != NULL);

    handler->needs_refresh = true;
}

void ui_handle_resize(UIHandler* handler) {
    assert(handler != NULL);

    getmaxyx(stdscr, handler->term_size.height, handler->term_size.width);
    ViewKind current_view = ui_get_current_kind(handler);
    if (!size_can_fit_in(handler->term_size, SCREEN_SIZE)) {
        if (current_view == SCREEN_ERROR_TERM_SIZE) {
            ui_pop_overlay(handler);
        }
        ErrorTermSizeView* error_term_size_view =
          arena_alloc(handler->ui_arena, sizeof(ErrorTermSizeView));

        char message[ERROR_VIEW_MESSAGE_MAX_LENGTH];
        snprintf(message,
                 ERROR_VIEW_MESSAGE_MAX_LENGTH,
                 "Terminal size (%dx%d) too small. Required size: (%dx%d)",
                 handler->term_size.width,
                 handler->term_size.height,
                 SCREEN_SIZE.width,
                 SCREEN_SIZE.height);
        error_view_init_data(error_term_size_view, message);
        ui_push_overlay(handler, error_term_size_view, SCREEN_ERROR_TERM_SIZE);
        return;
    } else {
        if (current_view == SCREEN_ERROR_TERM_SIZE) {
            ui_pop_overlay(handler);
        } else {
            view_stack_resize_current(&handler->view_stack, handler->ui_arena, handler->term_size);
        }
    }
}

void ui_resize_current(UIHandler* handler, Size size) {
    assert(handler != NULL);
    assert(size.width > 0);
    assert(size.height > 0);

    view_stack_resize_current(&handler->view_stack, handler->ui_arena, size);
}

void ui_pop_overlay(UIHandler* handler) {
    assert(handler != NULL);

    view_stack_pop_overlay(&handler->view_stack, handler->ui_arena);
}

void ui_handle_input(UIHandler* handler, Action* action, int ch) {
    assert(handler != NULL);
    assert(action != NULL);

    bool needs_redraw = false;
    ParkTuiView* current = view_stack_get_current_view(&handler->view_stack);
    current->view_handle_input(current->view_ptr, action, &needs_redraw, ch);
    if (needs_redraw) {
        handler->needs_refresh = true;
    }
}

ViewKind ui_get_current_kind(UIHandler* handler) {
    assert(handler != NULL);

    return view_stack_get_current_view(&handler->view_stack)->screen_kind;
}

Size* ui_get_mut_term_size(UIHandler* handler) {
    assert(handler != NULL);

    return &handler->term_size;
}

void ui_cleanup(UIHandler* handler) {
    assert(handler != NULL);

    view_stack_cleanup(&handler->view_stack);
}
