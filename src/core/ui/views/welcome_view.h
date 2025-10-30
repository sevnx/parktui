#pragma once

#include "lib/ui/window.h"
#include "core/action.h"
#include "ui/window.h"

typedef enum {
    LEVEL_NORMAL,
    LEVEL_NIGHTMARE,
    LEVEL_HELL,
    LEVEL_DEATH_SENTENCE,
} LEVEL;

typedef struct {
    ParkTuiWindow title;
    ParkTuiWindow levels;
    ParkTuiWindow instructions;
    ParkTuiWindow copyright;
    LEVEL level;
} WelcomeView;

void welcome_view_init_data(WelcomeView* view);

void welcome_view_init_windows(void* view_ptr, Arena* arena, Size size);

void welcome_view_draw(void* view_ptr, Arena* frame);

void welcome_view_refresh(void* view_ptr, Arena* frame);

void welcome_view_cleanup_windows(void* view_ptr);

void welcome_view_handle_input(void* view_ptr, Action* action, bool* needs_redraw, int ch);
