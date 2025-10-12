#pragma once

#include "../ui/view.h"
#include "../ui/window.h"
#include <string.h>

typedef struct {
    ParkTuiWindow title_window;
    ParkTuiWindow prompt_window;
    ParkTuiWindow copyright_window;
} WelcomeView;

void welcome_view_init(WelcomeView* screen, ParkTuiSize size, ParkTuiPosition position);

void welcome_view_draw(void* view_ptr);

void welcome_view_redraw(void* view_ptr);

void welcome_view_cleanup(void* view_ptr);

void welcome_view_handle_input(void* view_ptr, Action* action, bool* needs_redraw, int ch);
