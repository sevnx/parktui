#pragma once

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
    ParkTuiWindow middle;
    ParkTuiWindow status_bar;
    int count;
} GameView;

void game_view_top_bar_init(GameViewTopBar* top_bar,
                              const char* labels[],
                              const char* values[],
                              int section_count,
                              ParkTuiSize size,
                              ParkTuiPosition position);

void game_view_top_bar_update(GameViewTopBar* top_bar, const char* values[]);

void game_view_init(GameView* view,
                      const char* top_bar_values[],
                      ParkTuiSize size,
                      ParkTuiPosition position);

void game_view_cleanup(void* view_ptr);

void game_view_draw(void* view_ptr);

void game_view_redraw(void* view_ptr);

void game_view_handle_input(void* view_ptr, Action* action, bool* needs_redraw, int ch);
