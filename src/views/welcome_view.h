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
    ParkTuiWindow title;
    ParkTuiWindow prompt;
    ParkTuiWindow instruction;
    ParkTuiWindow copyright;
    LEVEL level;
} WelcomeView;

void welcome_view_init(WelcomeView* screen, Size size, Position position);

void welcome_view_draw(Arena* arena, const void* view_ptr);

void welcome_view_redraw(Arena* arena, const void* view_ptr);

void welcome_view_cleanup(void* view_ptr);

void welcome_view_handle_input(void* view_ptr, Action* action, bool* needs_redraw, int ch);

void welcome_view_update_prompt(Arena* arena, const void* view_ptr);
