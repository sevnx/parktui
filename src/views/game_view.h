#pragma once

#include "../alloc/arena.h"
#include "../ui/view.h"
#include "../ui/window.h"

#define TOP_BAR_SECTION_COUNT 4
#define TOP_BAR_HEIGHT 3
#define STATUS_BAR_HEIGHT 3

typedef struct {
    ParkTuiWindow* sections;
    char** labels;
    char** values;
    int section_count;
} GameViewTopBar;

typedef struct {
    GameViewTopBar top_bar;
    int count;
    ParkTuiWindow middle;
    ParkTuiWindow status_bar;
} GameView;

void game_view_top_bar_init(Arena* arena,
                            GameViewTopBar* top_bar,
                            const char* labels[],
                            const char* values[],
                            int section_count,
                            Size size,
                            Position position);

void game_view_init(
  Arena* arena, GameView* view, const char* top_bar_values[], Size size, Position position);

void game_view_cleanup(void* view_ptr);

void game_view_draw(Arena* frame, const void* view_ptr);

void game_view_redraw(Arena* frame, const void* view_ptr);

void game_view_handle_input(void* view_ptr, Action* action, bool* needs_redraw, int ch);
