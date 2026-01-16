#pragma once

#include "core/fsm/action.h"
#include "core/game/session_state.h"
#include "core/ui/components/progress_bar.h"
#include "lib/ui/window.h"

#define NB_STATS_INDICATORS 4

typedef struct {
    ParkTuiWindow title;
    ParkTuiWindow instructions;
    ProgressBar attractivity_bar;
    ProgressBar satisfaction_bar;
    ProgressBar prestige_bar;
    ProgressBar satisfaction_change_bar;
    ProgressBar daily_expenses_bar;
    ProgressBar frames_to_open_barrier_bar;
    SessionModifiers* modifiers;
} StatsView;

void stats_view_init_data(StatsView* view, SessionModifiers* modifiers);

void stats_view_init_windows(void* view_ptr, Arena* arena, Size size);

void stats_view_draw(void* view_ptr, Arena* frame);

void stats_view_refresh(void* view_ptr, Arena* frame);

void stats_view_cleanup_windows(void* view_ptr);

void stats_view_handle_input(void* view_ptr, Action* action, bool* needs_redraw, int ch);
