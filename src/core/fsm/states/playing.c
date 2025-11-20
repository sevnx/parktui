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

void fsm_state_playing_on_frame(void* fsm) {
    FSM* fsm_ptr = (FSM*)fsm;
    SessionState* session_state = &fsm_ptr->current_session->session_state;
    assert(session_state != NULL);
    session_state->time++;
    fsm_ptr->ui->needs_refresh = true;
}

// TODO : Remove these once events are implemented
void dummy_dialog_gain_callback(void* fsm, void* context);
void dummy_dialog_select_callback(void* fsm, void* context, uint8_t option_index);
void dummy_dialog_select_result_text_callback(uint8_t option_index,
                                              wchar_t* result_text,
                                              size_t result_text_max_length);

void fsm_state_playing_on_input(void* fsm, Action* action, int ch) {
    FSM* fsm_ptr = (FSM*)fsm;

    switch (ch) {
        case '1':
            dialog_init_confirm(&fsm_ptr->dialog_context,
                                L"Confirm",
                                L"You have gained 1000$",
                                dummy_dialog_gain_callback,
                                NULL);

            action->tag = ACTION_TRANSITION_TO;
            action->data.transition_to.state = STATE_PAUSE;
            break;
        case '2':
            dialog_init_select(
              &fsm_ptr->dialog_context,
              L"Confirm",
              L"Pick an option",
              (wchar_t*[]){ L"Gain 1000$", L"Lose 1000$", L"Gain 2000$", L"Lose 2000$" },
              4,
              dummy_dialog_select_callback,
              dummy_dialog_select_result_text_callback,
              NULL);

            action->tag = ACTION_TRANSITION_TO;
            action->data.transition_to.state = STATE_PAUSE;
            break;
        case TERM_ESC_KEY:
            action->tag = ACTION_TRANSITION_TO;
            action->data.transition_to.state = STATE_PAUSE;
            break;
        default:
            break;
    }
}

// TODO : Remove these once events are implemented

void dummy_dialog_gain_callback(void* fsm, void* context) {
    (void)context;
    FSM* fsm_ptr = (FSM*)fsm;
    SessionState* session_state = &fsm_ptr->current_session->session_state;
    session_state->balance += 1000;
}

void dummy_dialog_select_result_text_callback(uint8_t option_index,
                                              wchar_t* result_text,
                                              size_t result_text_max_length) {
    switch (option_index) {
        case 0:
            wcsncpy(result_text, L"Gain 1000$", result_text_max_length);
            break;
        case 1:
            wcsncpy(result_text, L"Lose 1000$", result_text_max_length);
            break;
        case 2:
            wcsncpy(result_text, L"Gain 2000$", result_text_max_length);
            break;
        case 3:
            wcsncpy(result_text, L"Lose 2000$", result_text_max_length);
            break;
        default:
            break;
    }
}

void dummy_dialog_select_callback(void* fsm, void* context, uint8_t option_index) {
    (void)context;
    FSM* fsm_ptr = (FSM*)fsm;
    SessionState* session_state = &fsm_ptr->current_session->session_state;

    switch (option_index) {
        case 0:
            session_state->balance += 1000;
            break;
        case 1:
            session_state->balance -= 1000;
            break;
        case 2:
            session_state->balance += 2000;
            break;
        case 3:
            session_state->balance -= 2000;
            break;
        default:
            break;
    }
}
