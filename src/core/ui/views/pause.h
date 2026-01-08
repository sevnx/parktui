#pragma once

#include "core/fsm/action.h"
#include "core/game/session_state.h"
#include "core/ui/components/menu_select.h"
#include "lib/ui/window.h"

typedef enum : int8_t {
    PAUSE_OPTION_RESUME = 0,
    PAUSE_OPTION_ABANDON_SESSION,
    PAUSE_OPTION_QUIT,
} PauseOption;

#define NB_PAUSE_OPTIONS 3

typedef struct {
    ParkTuiWindow title;
    int8_t selected_option;
    MenuSelect option_select;
    SessionStatus* session_status;
} PauseView;

void pause_view_init_data(PauseView* view, SessionStatus* session_status);

void pause_view_init_windows(void* view_ptr, Arena* arena, Size size);

void pause_view_draw(void* view_ptr, Arena* frame);

void pause_view_refresh(void* view_ptr, Arena* frame);

void pause_view_cleanup_windows(void* view_ptr);

void pause_view_handle_input(void* view_ptr, Action* action, bool* needs_redraw, int ch);
