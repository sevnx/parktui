#include "paused.h"
#include "core/fsm/fsm.h"
#include "core/fsm/states/paused.h"
#include "core/ui/ui_handler.h"
#include "core/ui/views/modal.h"
#include "core/ui/views/pause.h"
#include "lib/logger/logger.h"

void fsm_state_paused_on_enter(void* fsm) {
    FSM* fsm_ptr = (FSM*)fsm;
    ModalContext* modal_context = &fsm_ptr->modal_context;

    if (modal_context->kind != MODAL_KIND_EMPTY) {
        ModalView* modal_view = arena_alloc(fsm_ptr->arenas->ui, sizeof(ModalView));
        if (modal_view == NULL) {
            LOG_CRITICAL("Failed to allocate modal view");
        }
        modal_view_init_data(
          modal_view, fsm, &fsm_ptr->current_session->session_state, modal_context);
        ui_push_overlay(fsm_ptr->ui, modal_view, SCREEN_MODAL, fsm_ptr->ui->term_size);
        return;
    } else {
        PauseView* pause_view = arena_alloc(fsm_ptr->arenas->ui, sizeof(PauseView));
        if (pause_view == NULL) {
            LOG_CRITICAL("Failed to allocate pause view");
        }
        pause_view_init_data(pause_view);
        ui_push_overlay(fsm_ptr->ui, pause_view, SCREEN_PAUSE, fsm_ptr->ui->term_size);
    }
}

void fsm_state_paused_on_exit(void* fsm) {
    FSM* fsm_ptr = (FSM*)fsm;

    ui_pop_overlay(fsm_ptr->ui);
    modal_init_empty(&fsm_ptr->modal_context);
}

void fsm_state_paused_on_frame(void* fsm) {
    (void)fsm;
}

void fsm_state_paused_on_input(void* fsm, Action* action, int ch) {
    (void)fsm;
    (void)action;
    (void)ch;
}
