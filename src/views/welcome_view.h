#pragma once

#include "../ui/view.h"
#include "../ui/window.h"

typedef struct {
    ParkTuiWindow title;
    ParkTuiWindow prompt;
    ParkTuiWindow copyright;
} WelcomeView;

void welcome_view_init(WelcomeView* screen, Size size, Position position);

void welcome_view_draw(Arena* arena, const void* view_ptr);

void welcome_view_redraw(Arena* arena, const void* view_ptr);

void welcome_view_cleanup(void* view_ptr);

void welcome_view_handle_input(void* view_ptr, Action* action, bool* needs_redraw, int ch);
