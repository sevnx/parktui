#include "fsm.h"
#include "core/fsm/action.h"
#include "core/fsm/states.h"
#include "core/fsm/states/configuring.h"
#include "core/fsm/states/finished.h"
#include "core/fsm/states/paused.h"
#include "core/fsm/states/playing.h"
#include "core/map/list.h"
#include "lib/collection/dynamic_array.h"
#include "lib/ncurses/ncurses_portable.h"
#include "lib/time/constants.h"
#include "lib/time/instant.h"
#include <assert.h>

void fsm_execute_action(FSM* fsm, Action* action);

void fsm_init(FSM* fsm,
              GameArenas* game_memory,
              UIHandler* ui_handler,
              GameConfig game_config,
              StateKind initial_state) {
    static State states[] = {
        [STATE_CONFIGURING] = {
            .state_data = NULL,
            .on_enter = fsm_state_configuring_on_enter,
            .on_exit = fsm_state_configuring_on_exit,
            .on_frame = fsm_state_configuring_on_frame,
            .on_input = fsm_state_configuring_on_input,
        },
        [STATE_PLAYING] = {
            .state_data = NULL,
            .on_enter = fsm_state_playing_on_enter,
            .on_exit = fsm_state_playing_on_exit,
            .on_frame = fsm_state_playing_on_frame,
            .on_input = fsm_state_playing_on_input,
        },
        [STATE_PAUSE] = {
            .state_data = NULL,
            .on_enter = fsm_state_paused_on_enter,
            .on_exit = fsm_state_paused_on_exit,
            .on_frame = fsm_state_paused_on_frame,
            .on_input = fsm_state_paused_on_input,
        },
        [STATE_FINISHED] = {
            .state_data = NULL,
            .on_enter = fsm_state_finished_on_enter,
            .on_exit = fsm_state_finished_on_exit,
            .on_frame = fsm_state_finished_on_frame,
            .on_input = fsm_state_finished_on_input,
        },
    };

    fsm->arenas = game_memory;
    fsm->ui = ui_handler;
    fsm->states = states;
    fsm->status = FSM_LOOP_QUIT;
    fsm->current_state = STATE_NONE;
    fsm->current_session = NULL;
    fsm->game_config = game_config;
    DYNAMIC_ARRAY_INIT(fsm->maps);
    map_list_load(&fsm->maps, game_config.map_directory, fsm->arenas->game);
    StateEnterPayload initial_payload = { .configuring = { .unused = 0 } };
    fsm_transition_to(fsm, initial_state, &initial_payload);
}

void fsm_infinite_loop(FSM* fsm) {
    fsm->status = FSM_LOOP_CONTINUE;
    Instant last_cycle = instant_now();
    Action action;
    while (fsm->status == FSM_LOOP_CONTINUE) {
        action = (Action){ .tag = ACTION_NOOP };
        int input_ch = getch();
        if (input_ch != ERR) {
            Instant current_time = instant_now();
            int64_t elapsed_ms = instant_diff_ms(&current_time, &last_cycle);
            int64_t remaining_ms = MS_PER_SEC / fsm->ui->default_frames_per_second - elapsed_ms;
            wtimeout(stdscr, remaining_ms > 0 ? (int32_t)remaining_ms : 0);

            if (input_ch == KEY_RESIZE) {
                action.tag = ACTION_HANDLE_RESIZE;
            } else {
                if (ui_is_blocking(fsm->ui)) {
                    continue;
                }

                fsm->states[fsm->current_state].on_input(fsm, &action, input_ch);

                // If no action decided by state, then handled by the UI handler (so the view)
                if (action.tag == ACTION_NOOP) {
                    ui_handle_input(fsm->ui, &action, input_ch);
                }
            }
        } else {
            last_cycle = instant_now();
            wtimeout(stdscr, MS_PER_SEC / fsm->ui->default_frames_per_second);

            if (ui_is_blocking(fsm->ui)) {
                continue;
            }

            fsm->states[fsm->current_state].on_frame(fsm, &action);
        }

        fsm_execute_action(fsm, &action);
        ui_try_refresh(fsm->ui);
    }
}

void fsm_execute_action(FSM* fsm, Action* action) {
    switch (action->tag) {
        case ACTION_NOOP:
            break;
        case ACTION_QUIT:
            fsm->status = FSM_LOOP_QUIT;
            break;
        case ACTION_TRANSITION_TO:
            fsm_transition_to(
              fsm, action->data.transition_to.state, &action->data.transition_to.payload);
            break;
        case ACTION_HANDLE_RESIZE:
            ui_handle_resize(fsm->ui);
            ui_draw(fsm->ui);
            break;
        case ACTION_TRIGGER_EVENT: {
            StateEnterPayload payload = { .paused = { .pause.kind = OVERLAY_DIALOG,
                                                      .pause.data.dialog = { .dialog = { 0 } } } };
            event_to_dialog_context(action->data.trigger_event.event,
                                    &payload.paused.pause.data.dialog.dialog);
            fsm_transition_to(fsm, STATE_PAUSE, &payload);
            break;
        }
        case ACTION_UPGRADE_PURCHASED:
            Upgrade* upgrade = action->data.upgrade_purchased.upgrade;
            Session* session = fsm->current_session;
            if (session->session_state.modifiers.balance < upgrade->current_price) {
                break;
            }
            if (upgrade->current_level >= upgrade->description->max_level) {
                break;
            }
            session->session_state.modifiers.balance -= upgrade->current_price;
            session_state_apply_modifiers(&session->session_state,
                                          &upgrade->description->modifiers);
            upgrade_buy_level(upgrade);
            break;
        case ACTION_RELOAD_CURRENT:
            ui_draw(fsm->ui);
            break;
    }
}

void fsm_transition_to(FSM* fsm, StateKind next_state, StateEnterPayload* payload) {
    assert(fsm != NULL);
    assert(next_state != fsm->current_state);

    bool is_first_transition = fsm->current_state == STATE_NONE;

    if (fsm->current_state != STATE_NONE) {
        fsm->states[fsm->current_state].on_exit(fsm);
    }
    fsm->current_state = next_state;
    fsm->states[fsm->current_state].on_enter(fsm, payload);
    arena_clear(fsm->arenas->fsm_state);

    // We need to handle this to ensure that terminal has correct size otherwise we show the error
    // screen.
    if (is_first_transition) {
        ui_handle_resize(fsm->ui);
    }

    ui_draw(fsm->ui);
}
