#pragma once

#include "alloc/arena.h"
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

void game_view_init(
  Arena* arena, GameView* view, HUDData* hud_data, int* count, Size size, Position position);

void game_view_cleanup(void* view_ptr);

void game_view_draw(Arena* frame, const void* view_ptr);

void game_view_redraw(Arena* frame, const void* view_ptr);

void game_view_handle_input(void* view_ptr, Action* action, bool* needs_redraw, int ch);
