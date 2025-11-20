#pragma once

#include "core/fsm/action.h"
#include "core/fsm/dialog.h"
#include "core/fsm/fsm.h"
#include "lib/ui/window.h"

typedef struct {
    FSM* fsm;
    ParkTuiWindow dialog;
    SessionState* session_state;
    DialogContext* dialog_context;
    int8_t previous_option;
} DialogView;

void dialog_view_init_data(DialogView* view,
                           FSM* fsm,
                           SessionState* session_state,
                           DialogContext* dialog_context);

void dialog_view_init_windows(void* view_ptr, Arena* arena, Size size);

void dialog_view_draw(void* view_ptr, Arena* frame);

void dialog_view_refresh(void* view_ptr, Arena* frame);

void dialog_view_cleanup_windows(void* view_ptr);

void dialog_view_handle_input(void* view_ptr, Action* action, bool* needs_redraw, int ch);
