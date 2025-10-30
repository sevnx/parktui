#pragma once

#include "lib/ui/window.h"
#include "lib/alloc/arena.h"
#include "core/action.h"

#define ERROR_VIEW_MESSAGE_MAX_LENGTH 100
typedef struct {
    ParkTuiWindow window;
    char message[ERROR_VIEW_MESSAGE_MAX_LENGTH];
} ErrorTermSizeView;

void error_view_init_data(ErrorTermSizeView* view, const char* message);

void error_view_init_windows(void* view_ptr, Arena* arena, Size size);

void error_view_draw(void* view_ptr, Arena* frame);

void error_view_refresh(void* view_ptr, Arena* frame);

void error_view_cleanup_windows(void* view_ptr);

void error_view_handle_input(void* view_ptr, Action* action, bool* needs_redraw, int ch);
