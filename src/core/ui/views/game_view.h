#pragma once

#include "lib/alloc/arena.h"
#include "lib/ui/window.h"
#include "core/action.h"
#include "ui/window.h"

/** Data displayed in the HUD. */
typedef struct {
    int* occupied_places;
    int* total_places;
    /** Satisfaction value (0.0 to 1.0) */
    double* satisfaction;
    /** Balance state in dollars */
    double* balance;
    /** Time since start in seconds */
    int* time;
} HUDData;

typedef struct {
    HUDData* hud_data;
    ParkTuiWindow hud;
    ParkTuiWindow middle;
    ParkTuiWindow status_bar;
    int* count;
} GameView;

void game_view_init_data(GameView* view, HUDData* hud_data, int* count);

void game_view_init_windows(void* view_ptr, Arena* arena, Size screen_size);

void game_view_draw(void* view_ptr, Arena* frame);

void game_view_refresh(void* view_ptr, Arena* frame);

void game_view_cleanup_windows(void* view_ptr);

void game_view_handle_input(void* view_ptr, Action* action, bool* needs_redraw, int ch);
