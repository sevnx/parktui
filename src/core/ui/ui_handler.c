#include "ui_handler.h"
#include "core/ui/view_list.h"
#include "core/ui/views/dialog.h"
#include "core/ui/views/error.h"
#include "core/ui/views/game_over.h"
#include "core/ui/views/map_select.h"
#include "core/ui/views/pause.h"
#include "core/ui/views/session.h"
#include "core/ui/views/stats.h"
#include "core/ui/views/upgrade.h"
#include "core/ui/views/welcome.h"
#include "lib/alloc/arena.h"
#include "lib/error/exit.h"
#include "lib/logger/logger.h"
#include "lib/ui/layout_utils.h"
#include <assert.h>
#include <wchar.h>

typedef struct {
    void (*view_cleanup_windows)(void* view_ptr);
    void (*view_init_windows)(void* view_ptr, Arena* arena, Size screen_size);
    void (*view_draw)(void* view_ptr, Arena* frame);
    void (*view_refresh)(void* view_ptr, Arena* frame);
    void (*view_handle_input)(void* view_ptr, Action* action, bool* needs_redraw, int ch);
} ViewCallbacks;

static const ViewCallbacks view_callbacks[] = {
    [SCREEN_GAME] = {
        .view_cleanup_windows = session_view_cleanup_windows,
        .view_init_windows = session_view_init_windows,
        .view_draw = session_view_draw,
        .view_refresh = session_view_refresh,
        .view_handle_input = session_view_handle_input,
    },
    [SCREEN_WELCOME] = {
        .view_cleanup_windows = welcome_view_cleanup_windows,
        .view_init_windows = welcome_view_init_windows,
        .view_draw = welcome_view_draw,
        .view_refresh = welcome_view_refresh,
        .view_handle_input = welcome_view_handle_input,
    },
    [SCREEN_MAP_SELECT] = {
        .view_cleanup_windows = map_select_view_cleanup_windows,
        .view_init_windows = map_select_view_init_windows,
        .view_draw = map_select_view_draw,
        .view_refresh = map_select_view_refresh,
        .view_handle_input = map_select_view_handle_input,
    },
    [SCREEN_DIALOG] = {
        .view_cleanup_windows = dialog_view_cleanup_windows,
        .view_init_windows = dialog_view_init_windows,
        .view_draw = dialog_view_draw,
        .view_refresh = dialog_view_refresh,
        .view_handle_input = dialog_view_handle_input,
    },
    [SCREEN_ERROR] = {
        .view_cleanup_windows = error_view_cleanup_windows,
        .view_init_windows = error_view_init_windows,
        .view_draw = error_view_draw,
        .view_refresh = error_view_refresh,
        .view_handle_input = error_view_handle_input,
    },
    [SCREEN_PAUSE] = {
        .view_cleanup_windows = pause_view_cleanup_windows,
        .view_init_windows = pause_view_init_windows,
        .view_draw = pause_view_draw,
        .view_refresh = pause_view_refresh,
        .view_handle_input = pause_view_handle_input,
    },
    [SCREEN_GAME_OVER] = {
        .view_cleanup_windows = game_over_view_cleanup_windows,
        .view_init_windows = game_over_view_init_windows,
        .view_draw = game_over_view_draw,
        .view_refresh = game_over_view_refresh,
        .view_handle_input = game_over_view_handle_input,
    },
    [SCREEN_NONE] = {
        .view_cleanup_windows = NULL,
        .view_init_windows = NULL,
        .view_draw = NULL,
        .view_refresh = NULL,
        .view_handle_input = NULL,
    },
    [SCREEN_UPGRADE] = {
        .view_cleanup_windows = upgrade_view_cleanup_windows,
        .view_init_windows = upgrade_view_init_windows,
        .view_draw = upgrade_view_draw,
        .view_refresh = upgrade_view_refresh,
        .view_handle_input = upgrade_view_handle_input,
    },
    [SCREEN_STATS] = {
        .view_cleanup_windows = stats_view_cleanup_windows,
        .view_init_windows = stats_view_init_windows,
        .view_draw = stats_view_draw,
        .view_refresh = stats_view_refresh,
        .view_handle_input = stats_view_handle_input,
    },
};

static void ui_update_width(UIHandler* handler) {
    assert(handler != NULL);

    int height, width;
    getmaxyx(stdscr, height, width);
    if (height < 0 || width < 0) {
        EXIT_WITH_MESSAGE("UI | FAILED TO GET TERMINAL SIZE");
    }
    handler->term_size.width = (uint16_t)width;
    handler->term_size.height = (uint16_t)height;
}

void ui_init(UIHandler* handler,
             Arena* ui_arena,
             Arena* frame_arena,
             uint16_t default_frames_per_second) {
    assert(handler != NULL);
    assert(ui_arena != NULL);
    assert(frame_arena != NULL);
    assert(default_frames_per_second > 0);

    handler->ui_arena = ui_arena;
    handler->frame_arena = frame_arena;
    handler->default_frames_per_second = default_frames_per_second;
    handler->needs_refresh = false;
    handler->term_size = (Size){ .width = 0, .height = 0 };
    ui_update_width(handler);
    view_stack_init(&handler->view_stack, handler->ui_arena);
}

void ui_set_base(UIHandler* handler, void* view_ptr, ViewKind screen_kind, Size screen_size) {
    assert(handler != NULL);
    assert(view_ptr != NULL);
    assert(screen_kind != SCREEN_NONE);
    assert(screen_size.width > 0 && screen_size.height > 0);

    if (handler->view_stack.base.view.view_ptr != NULL) {
        parktui_view_cleanup(&handler->view_stack.base.view);
        arena_clear(handler->ui_arena);
    }

    LOG_DEBUG("UI - SET BASE VIEW - %d", screen_kind);

    ViewCallbacks callbacks = view_callbacks[screen_kind];
    view_stack_set_base(&handler->view_stack,
                        screen_kind,
                        screen_size,
                        view_ptr,
                        callbacks.view_cleanup_windows,
                        callbacks.view_init_windows,
                        callbacks.view_draw,
                        callbacks.view_refresh,
                        callbacks.view_handle_input);
}

void ui_reset_base(UIHandler* handler) {
    assert(handler != NULL);

    if (handler->view_stack.base.view.view_ptr != NULL) {
        parktui_view_cleanup(&handler->view_stack.base.view);
        arena_clear(handler->ui_arena);
    }

    handler->view_stack.base.view.view_ptr = NULL;
    handler->view_stack.base.view.view_cleanup_windows = NULL;
    handler->view_stack.base.view.view_init_windows = NULL;
    handler->view_stack.base.view.view_draw = NULL;
    handler->view_stack.base.view.view_refresh = NULL;
    handler->view_stack.base.view.view_handle_input = NULL;
}

void ui_push_overlay(UIHandler* handler, void* view_ptr, ViewKind screen_kind, Size screen_size) {
    assert(handler != NULL);
    assert(view_ptr != NULL);
    assert(screen_kind != SCREEN_NONE);
    assert(screen_size.width > 0 && screen_size.height > 0);

    LOG_DEBUG("UI - PUSH OVERLAY - %d", screen_kind);

    ViewCallbacks callbacks = view_callbacks[screen_kind];
    view_stack_push_overlay(&handler->view_stack,
                            screen_kind,
                            screen_size,
                            view_ptr,
                            callbacks.view_cleanup_windows,
                            callbacks.view_init_windows,
                            callbacks.view_draw,
                            callbacks.view_refresh,
                            callbacks.view_handle_input);
}

void ui_draw(UIHandler* handler) {
    assert(handler != NULL);

    ParkTuiView* current = view_stack_get_current_view(&handler->view_stack);

    assert(current != NULL);
    assert(current->screen_kind != SCREEN_NONE);

    LOG_DEBUG("UI - DRAW - %d", current->screen_kind);

    parktui_view_draw(handler->frame_arena, view_stack_get_current_view(&handler->view_stack));
    arena_clear(handler->frame_arena);
}

void ui_try_refresh(UIHandler* handler) {
    assert(handler != NULL);

    ParkTuiView* current = view_stack_get_current_view(&handler->view_stack);
    assert(current != NULL);
    assert(current->screen_kind != SCREEN_NONE);

    if (handler->needs_refresh) {
        parktui_view_refresh(handler->frame_arena, current);
        arena_clear(handler->frame_arena);

        handler->needs_refresh = false;
    }
}

void ui_handle_resize(UIHandler* handler) {
    assert(handler != NULL);

    ui_update_width(handler);

    ViewKind current_view = ui_get_current_kind(handler);
    if (current_view == SCREEN_ERROR) {
        ui_pop_overlay(handler);
    }

    if (!size_can_fit_in(handler->term_size, SCREEN_SIZE)) {
        ErrorView* error_term_size_view = arena_alloc(handler->ui_arena, sizeof(ErrorView));

        wchar_t message[ERROR_VIEW_MESSAGE_MAX_LENGTH];
        swprintf(message,
                 ERROR_VIEW_MESSAGE_MAX_LENGTH,
                 L"Terminal size (%dx%d) too small. Required size: (%dx%d)",
                 handler->term_size.width,
                 handler->term_size.height,
                 SCREEN_SIZE.width,
                 SCREEN_SIZE.height);
        error_view_init_data(error_term_size_view, message);
        ui_push_overlay(handler, error_term_size_view, SCREEN_ERROR, handler->term_size);
        return;
    } else {
        view_stack_resize_current(&handler->view_stack, handler->term_size);
    }
}

void ui_pop_overlay(UIHandler* handler) {
    assert(handler != NULL);

    LOG_DEBUG("UI - POP OVERLAY");

    view_stack_pop_overlay(&handler->view_stack);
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

bool ui_is_blocking(UIHandler* handler) {
    assert(handler != NULL);
    return ui_get_current_kind(handler) == SCREEN_ERROR;
}

ViewKind ui_get_current_kind(UIHandler* handler) {
    assert(handler != NULL);

    return view_stack_get_current_view(&handler->view_stack)->screen_kind;
}

void ui_cleanup(UIHandler* handler) {
    assert(handler != NULL);

    view_stack_cleanup(&handler->view_stack);
}
