#pragma once

#include "core/config/level.h"
#include "core/fsm/action.h"
#include "core/ui/components/menu_select.h"
#include "lib/ui/window.h"

typedef struct {
    ParkTuiWindow title;
    MenuSelect level_select;
    ParkTuiWindow instructions;
    ParkTuiWindow copyright;
} WelcomeView;

void welcome_view_init_data(WelcomeView* view, Level* current_level);

void welcome_view_init_windows(void* view_ptr, Arena* arena, Size size);

void welcome_view_draw(void* view_ptr, Arena* frame);

void welcome_view_refresh(void* view_ptr, Arena* frame);

void welcome_view_cleanup_windows(void* view_ptr);

void welcome_view_handle_input(void* view_ptr, Action* action, bool* needs_redraw, int ch);
