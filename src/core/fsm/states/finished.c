#include "finished.h"
#include "core/fsm/fsm.h"
#include "core/ui/ui_handler.h"
#include "core/ui/views/game_over.h"
#include "lib/error/exit.h"
#include <stdlib.h>

void fsm_state_finished_on_enter(FSM* fsm, StateEnterPayload* payload) {
    (void)payload;
    if (fsm->current_session == NULL) {
        EXIT_WITH_MESSAGE("Current session is NULL");
    }

    SessionState* session_state = &fsm->current_session->session_state;
    GameOverView* game_over_view = arena_alloc(fsm->arenas->ui, sizeof(GameOverView));
    if (game_over_view == NULL) {
        EXIT_WITH_MESSAGE("Failed to allocate game over view");
    }

    game_over_view_init_data(game_over_view, session_state, payload->finished.status);
    ui_reset_base(fsm->ui);
    ui_set_base(fsm->ui, game_over_view, SCREEN_GAME_OVER, fsm->ui->term_size);
}

void fsm_state_finished_on_exit(FSM* fsm) {
    ui_reset_base(fsm->ui);
}

void fsm_state_finished_on_frame(FSM* fsm, Action* action) {
    (void)fsm;
    (void)action;
}

void fsm_state_finished_on_input(FSM* fsm, Action* action, int ch) {
    (void)fsm;

    if (ch == KEY_RESIZE) {
        return;
    }

    action->tag = ACTION_TRANSITION_TO;
    action->data.transition_to.state = STATE_CONFIGURING;
    action->data.transition_to.payload.configuring.unused = 0;
}
