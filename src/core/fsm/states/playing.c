#include "playing.h"
#include "core/fsm/action.h"
#include "core/fsm/dialog.h"
#include "core/fsm/fsm.h"
#include "core/fsm/states.h"
#include "core/game/session.h"
#include "core/ui/ui_handler.h"
#include "core/ui/views/session.h"
#include "lib/logger/logger.h"
#include "lib/ui/terminal.h"
#include <assert.h>
#include <stdlib.h>

void fsm_state_playing_on_enter(void* fsm) {
    FSM* fsm_ptr = (FSM*)fsm;

    if (fsm_ptr->current_session == NULL) {
        fsm_ptr->current_session = arena_alloc(fsm_ptr->arenas->session, sizeof(Session));
        if (fsm_ptr->current_session == NULL) {
            fprintf(stderr, "Failed to allocate session\n");
            exit(EXIT_FAILURE);
        }
        session_init(fsm_ptr->current_session, fsm_ptr->arenas->session, fsm_ptr->session_config);
    }

    HUDData* hud_data = arena_alloc(fsm_ptr->arenas->ui, sizeof(HUDData));
    SessionState* session_state = &fsm_ptr->current_session->session_state;
    hud_data->occupied_places = &fsm_ptr->current_session->parking.parking_slot_occupied_count;
    hud_data->total_places = &fsm_ptr->current_session->parking.parking_slot_count;
    hud_data->satisfaction = &session_state->satisfaction;
    hud_data->balance = &session_state->balance;
    hud_data->time = &session_state->time;

    UIHandler* ui = fsm_ptr->ui;

    if (ui->view_stack.base.view.view_ptr != NULL &&
        ui->view_stack.base.view.screen_kind == SCREEN_GAME) {
        LOG_WARN("Game view already set, skipping");
        return;
    } else {
        SessionView* game_view = arena_alloc(fsm_ptr->arenas->ui, sizeof(SessionView));
        if (game_view == NULL) {
            fprintf(stderr, "Failed to allocate game view\n");
            exit(EXIT_FAILURE);
        }

        session_view_init_data(game_view, hud_data, &fsm_ptr->current_session->parking.map);
        ui_set_base(fsm_ptr->ui, game_view, SCREEN_GAME, fsm_ptr->ui->term_size);
    }
}

void fsm_state_playing_on_exit(void* fsm) {
    (void)fsm;
}

void fsm_state_playing_on_frame(void* fsm, Action* action) {
    FSM* fsm_ptr = (FSM*)fsm;
    SessionState* session_state = &fsm_ptr->current_session->session_state;
    assert(session_state != NULL);
    session_state->time++;
    fsm_ptr->ui->needs_refresh = true;

    Event* event = session_try_trigger_event(fsm_ptr->current_session);
    if (event != NULL) {
        action->tag = ACTION_TRIGGER_EVENT;
        action->data.trigger_event.event = event;
    }
}

void fsm_state_playing_on_input(void* fsm, Action* action, int ch) {
    (void)fsm;

    switch (ch) {
        case TERM_ESC_KEY:
            action->tag = ACTION_TRANSITION_TO;
            action->data.transition_to.state = STATE_PAUSE;
            break;
        default:
            break;
    }
}
