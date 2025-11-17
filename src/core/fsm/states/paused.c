#include "paused.h"
#include "core/fsm/fsm.h"
#include "core/fsm/states/paused.h"
#include "core/ui/ui_handler.h"
#include "core/ui/views/dialog.h"
#include "core/ui/views/pause.h"
#include "lib/logger/logger.h"

void fsm_state_paused_on_enter(void* fsm) {
    FSM* fsm_ptr = (FSM*)fsm;
    DialogContext* dialog_context = &fsm_ptr->dialog_context;

    if (dialog_context->kind != DIALOG_KIND_EMPTY) {
        DialogView* dialog_view = arena_alloc(fsm_ptr->arenas->ui, sizeof(DialogView));
        if (dialog_view == NULL) {
            LOG_CRITICAL("Failed to allocate dialog view");
        }
        dialog_view_init_data(
          dialog_view, fsm, &fsm_ptr->current_session->session_state, dialog_context);
        ui_push_overlay(fsm_ptr->ui, dialog_view, SCREEN_DIALOG, fsm_ptr->ui->term_size);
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
    dialog_init_empty(&fsm_ptr->dialog_context);
}

void fsm_state_paused_on_frame(void* fsm, Action* action) {
    (void)fsm;
    (void)action;
}

void fsm_state_paused_on_input(void* fsm, Action* action, int ch) {
    (void)fsm;
    (void)action;
    (void)ch;
}
