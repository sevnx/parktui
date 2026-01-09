#pragma once

#include "core/fsm/action.h"
#include "core/game/session_state.h"
#include "core/ui/components/stat_card.h"
#include "lib/ui/window.h"

typedef enum {
    STAT_CARD_KIND_DAYS,
    STAT_CARD_KIND_MONEY,
    STAT_CARD_KIND_CARS,
} StatCardKind;

#define STAT_CARD_KIND_COUNT 3

typedef struct {
    ParkTuiWindow title;
    StatCard stat_cards[STAT_CARD_KIND_COUNT];
    ParkTuiWindow footer;
    SessionState* session_state;
    SessionStatus status;
} GameOverView;

void game_over_view_init_data(GameOverView* view,
                              SessionState* session_state,
                              SessionStatus status);

void game_over_view_init_windows(void* view_ptr, Arena* arena, Size size);

void game_over_view_draw(void* view_ptr, Arena* frame);

void game_over_view_refresh(void* view_ptr, Arena* frame);

void game_over_view_cleanup_windows(void* view_ptr);

void game_over_view_handle_input(void* view_ptr, Action* action, bool* needs_redraw, int ch);
