#include "fsm.h"
#include "core/action.h"
#include "core/fsm/states.h"
#include "core/fsm/states/configuring.h"
#include "core/fsm/states/playing.h"
#include "lib/time/constants.h"
#include "lib/time/instant.h"
#include <assert.h>
#include <ncurses.h>

void fsm_execute_action(FSM* fsm, Action* action);

void fsm_init(FSM* fsm, Arena* arena, Game* game, StateKind initial_state) {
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
    };

    fsm->game = game;
    fsm->state_arena = arena;
    fsm->states = states;
    fsm->loop_status = FSM_LOOP_QUIT;
    fsm->current_state = STATE_NONE;
    fsm->current_session = NULL;
    fsm_transition_to(fsm, initial_state);
}

void fsm_infinite_loop(FSM* fsm) {
    fsm->loop_status = FSM_LOOP_CONTINUE;
    Instant last_cycle = instant_now();
    int input_ch = ERR;
    Action action;
    while (fsm->loop_status == FSM_LOOP_CONTINUE) {
        input_ch = getch();
        if (input_ch != ERR) {
            Instant current_time = instant_now();
            int64_t elapsed_ms = instant_diff_ms(&current_time, &last_cycle);
            int64_t remaining_ms =
              MS_PER_SEC / fsm->game->ui_handler.default_frames_per_second - elapsed_ms;
            wtimeout(stdscr, remaining_ms > 0 ? (int32_t)remaining_ms : 0);

            action = (Action){ .tag = ACTION_NOOP };
            if (input_ch == KEY_RESIZE) {
                action.tag = ACTION_HANDLE_RESIZE;
            } else {
                fsm->states[fsm->current_state].on_input(fsm, &action, input_ch);

                // If no action decided by state, then handled by the UI handler (so the view)
                if (action.tag == ACTION_NOOP) {
                    ui_handle_input(&fsm->game->ui_handler, &action, input_ch);
                }
            }

            fsm_execute_action(fsm, &action);
        } else {
            last_cycle = instant_now();
            wtimeout(stdscr, MS_PER_SEC / fsm->game->ui_handler.default_frames_per_second);

            fsm->states[fsm->current_state].on_frame(fsm);
        }

        ui_try_refresh(&fsm->game->ui_handler);
    }
}

void fsm_execute_action(FSM* fsm, Action* action) {
    switch (action->tag) {
        case ACTION_NOOP:
            break;
        case ACTION_QUIT:
            fsm->loop_status = FSM_LOOP_QUIT;
            break;
        case ACTION_TRANSITION_TO:
            fsm_transition_to(fsm, action->data.transition_to.state);
            break;
        case ACTION_HANDLE_RESIZE:
            ui_handle_resize(&fsm->game->ui_handler);
            ui_draw(&fsm->game->ui_handler);
            break;
    }
}

void fsm_transition_to(FSM* fsm, StateKind next_state) {
    assert(fsm != NULL);
    assert(next_state != fsm->current_state);

    bool is_first_transition = fsm->current_state == STATE_NONE;

    if (fsm->current_state != STATE_NONE) {
        fsm->states[fsm->current_state].on_exit(fsm);
    }
    fsm->current_state = next_state;
    fsm->states[fsm->current_state].on_enter(fsm);
    arena_clear(fsm->state_arena);

    // We need to handle this to ensure that terminal has correct size otherwise we show the error
    // screen.
    if (is_first_transition) {
        ui_handle_resize(&fsm->game->ui_handler);
    }

    ui_draw(&fsm->game->ui_handler);
}
