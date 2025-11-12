#pragma once

#include "core/fsm/action.h"
#include "core/fsm/fsm.h"
#include "core/fsm/modal.h"
#include "lib/ui/window.h"

typedef struct {
    FSM* fsm;
    ParkTuiWindow modal;
    SessionState* session_state;
    ModalContext* modal_context;
    int8_t previous_option;
    void* context;
} ModalView;

void modal_view_init_data(ModalView* view,
                          FSM* fsm,
                          SessionState* session_state,
                          ModalContext* modal_context);

void modal_view_init_windows(void* view_ptr, Arena* arena, Size size);

void modal_view_draw(void* view_ptr, Arena* frame);

void modal_view_refresh(void* view_ptr, Arena* frame);

void modal_view_cleanup_windows(void* view_ptr);

void modal_view_handle_input(void* view_ptr, Action* action, bool* needs_redraw, int ch);
