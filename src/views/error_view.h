#pragma once

#include "../ui/view.h"
#include "../ui/window.h"

#define ERROR_VIEW_MESSAGE_MAX_LENGTH 100
typedef struct {
    char message[ERROR_VIEW_MESSAGE_MAX_LENGTH];
    ParkTuiWindow window;
} ErrorTermSizeView;

void error_view_init(ErrorTermSizeView* view, Arena* arena, Size size, const char* message);

void error_view_draw(Arena* arena, const void* view_ptr);

void error_view_redraw(Arena* arena, const void* view_ptr);

void error_view_cleanup(void* view_ptr);

void error_view_handle_input(void* view_ptr, Action* action, bool* needs_redraw, int ch);
