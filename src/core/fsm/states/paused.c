#include "paused.h"
#include "core/fsm/fsm.h"
#include "core/fsm/states/paused.h"
#include "core/ui/ui_handler.h"
#include "core/ui/views/dialog.h"
#include "core/ui/views/pause.h"
#include "lib/error/exit.h"
#include <stdlib.h>

void fsm_state_paused_on_enter(FSM* fsm) {
    DialogContext* dialog_context = &fsm->dialog_context;

    if (dialog_context->kind != DIALOG_KIND_EMPTY) {
        DialogView* dialog_view = arena_alloc(fsm->arenas->ui, sizeof(DialogView));
        if (dialog_view == NULL) {
            EXIT_WITH_MESSAGE("Failed to allocate dialog view");
        }
        dialog_view_init_data(
          dialog_view, fsm, &fsm->current_session->session_state, dialog_context);
        ui_push_overlay(fsm->ui, dialog_view, SCREEN_DIALOG, fsm->ui->term_size);
        return;
    } else {
        PauseView* pause_view = arena_alloc(fsm->arenas->ui, sizeof(PauseView));
        if (pause_view == NULL) {
            EXIT_WITH_MESSAGE("Failed to allocate pause view");
        }
        pause_view_init_data(pause_view);
        ui_push_overlay(fsm->ui, pause_view, SCREEN_PAUSE, fsm->ui->term_size);
    }
}

void fsm_state_paused_on_exit(FSM* fsm) {
    ui_pop_overlay(fsm->ui);
    dialog_init_empty(&fsm->dialog_context);
}

void fsm_state_paused_on_frame(FSM* fsm, Action* action) {
    (void)fsm;
    (void)action;
}

void fsm_state_paused_on_input(FSM* fsm, Action* action, int ch) {
    (void)fsm;
    (void)action;
    (void)ch;
}
