#pragma once

#include "../ui/view.h"
#include "../ui/window.h"

typedef enum {
    LEVEL_NORMAL,
    LEVEL_NIGHTMARE,
    LEVEL_HELL,
    LEVEL_DEATH_SENTENCE,
} LEVEL;

typedef struct {
    ParkTuiWindow win_title;
    ParkTuiWindow win_levels;
    ParkTuiWindow win_instructions;
    ParkTuiWindow win_copyright;
    LEVEL level;
} WelcomeView;

void welcome_view_init(WelcomeView* screen, Arena* arena, Size size, Position position);

void welcome_view_draw(Arena* arena, const void* view_ptr);

void welcome_view_redraw(Arena* arena, const void* view_ptr);

void welcome_view_cleanup(void* view_ptr);

void welcome_view_handle_input(void* view_ptr, Action* action, bool* needs_redraw, int ch);
