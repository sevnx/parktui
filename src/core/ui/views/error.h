#pragma once

#include "core/fsm/action.h"
#include "lib/alloc/arena.h"
#include "lib/ui/window.h"

#define ERROR_VIEW_MESSAGE_MAX_LENGTH 100
typedef struct {
    ParkTuiWindow window;
    wchar_t message[ERROR_VIEW_MESSAGE_MAX_LENGTH];
} ErrorView;

void error_view_init_data(ErrorView* view, const wchar_t* message);

void error_view_init_windows(void* view_ptr, Arena* arena, Size size);

void error_view_draw(void* view_ptr, Arena* frame);

void error_view_refresh(void* view_ptr, Arena* frame);

void error_view_cleanup_windows(void* view_ptr);

void error_view_handle_input(void* view_ptr, Action* action, bool* needs_redraw, int ch);
