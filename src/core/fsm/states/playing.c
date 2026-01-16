#include "playing.h"
#include "core/fsm/action.h"
#include "core/fsm/fsm.h"
#include "core/fsm/states.h"
#include "core/game/session.h"
#include "core/game/session_time.h"
#include "core/game/vehicle/manager.h"
#include "core/game/vehicle/vehicle.h"
#include "core/ui/ui_handler.h"
#include "core/ui/views/session.h"
#include "lib/logger/logger.h"
#include "lib/ui/terminal.h"
#include <assert.h>
#include <stdlib.h>

void fsm_state_playing_on_enter(FSM* fsm, StateEnterPayload* payload) {
    (void)payload;
    if (fsm->current_session == NULL) {
        fsm->current_session = arena_alloc(fsm->arenas->session, sizeof(Session));
        if (fsm->current_session == NULL) {
            fprintf(stderr, "Failed to allocate session\n");
            exit(EXIT_FAILURE);
        }
        session_init(fsm->current_session, fsm->arenas->session, fsm->session_config);
    }

    HUDData* hud_data = arena_alloc(fsm->arenas->ui, sizeof(HUDData));
    SessionState* session_state = &fsm->current_session->session_state;
    hud_data->occupied_places = &fsm->current_session->parking.parked_vehicle_count;
    hud_data->total_places = &fsm->current_session->parking.parking_slot_count;
    hud_data->satisfaction = &session_state->modifiers.satisfaction;
    hud_data->balance = &session_state->modifiers.balance;
    hud_data->time = &session_state->time;

    UIHandler* ui = fsm->ui;

    if (ui->view_stack.base.view.view_ptr != NULL &&
        ui->view_stack.base.view.screen_kind == SCREEN_GAME) {
        // This happens when we transition back to playing from an overlay
    } else {
        SessionView* game_view = arena_alloc(fsm->arenas->ui, sizeof(SessionView));
        if (game_view == NULL) {
            fprintf(stderr, "Failed to allocate game view\n");
            exit(EXIT_FAILURE);
        }

        session_view_init_data(game_view,
                               &fsm->current_session->vehicle_manager,
                               hud_data,
                               &fsm->current_session->parking);
        ui_set_base(fsm->ui, game_view, SCREEN_GAME, fsm->ui->term_size);
    }
}

void fsm_state_playing_on_exit(FSM* fsm) {
    (void)fsm;
}

void fsm_state_playing_on_frame(FSM* fsm, Action* action) {
    SessionState* session_state = &fsm->current_session->session_state;
    assert(session_state != NULL);

    session_state_handle_tick(session_state);

    if (session_state->modifiers.waiting_to_spawn_count > 0) {
        if (vehicle_manager_spawn_vehicle(&fsm->current_session->vehicle_manager,
                                          &fsm->current_session->parking)) {
            session_state->modifiers.waiting_to_spawn_count--;
        }
    }

    // Tick vehicles
    VehicleManagerIterator iterator;
    vehicle_manager_iterator_init(&iterator, &fsm->current_session->vehicle_manager);
    while (vehicle_manager_iterator_has_next(&iterator)) {
        Vehicle* vehicle = iterator.current;
        VehicleStateKind vehicle_state = vehicle_manager_tick_vehicle(
          &fsm->current_session->vehicle_manager, &iterator, &fsm->current_session->parking);

        if (vehicle_state == VEHICLE_STATE_EXITED) {
            uint16_t hours_spent =
              (uint16_t)(vehicle->since_spawn.days * SESSION_TIME_HOURS_PER_DAY +
                         vehicle->since_spawn.hours + (vehicle->since_spawn.minutes > 0 ? 1 : 0));
            double car_income = hours_spent * session_state->modifiers.hourly_rate;
            LOG_INFO("VEHICLE - EXITED | %d | HOURS %d | INCOME $%.2f",
                     vehicle->id,
                     hours_spent,
                     car_income);

            session_state->modifiers.balance += car_income;
            session_state->statistics.total_money_earned += car_income;
        } else {
            vehicle_manager_iterator_advance(&iterator);
        }
    }

    Event* event = session_try_trigger_event(fsm->current_session);
    if (event != NULL) {
        action->tag = ACTION_TRIGGER_EVENT;
        action->data.trigger_event.event = event;
    }

    if (session_state->modifiers.status != SESSION_STATUS_RUNNING) {
        action->tag = ACTION_TRANSITION_TO;
        action->data.transition_to.state = STATE_FINISHED;
    }

    fsm->ui->needs_refresh = true;
}

void fsm_state_playing_on_input(FSM* fsm, Action* action, int ch) {
    Session* session = fsm->current_session;
    VehicleManager* manager = &session->vehicle_manager;

    DriveDirection drive_dir =
      manager->reverse_manual_vehicle_control ? DRIVE_REVERSE : DRIVE_FORWARD;

    switch (ch) {
        case TERM_ESC_KEY:
            action->tag = ACTION_TRANSITION_TO;
            action->data.transition_to.state = STATE_PAUSE;
            action->data.transition_to.payload.paused.pause.kind = OVERLAY_PAUSE;
            break;
        case 'e':
            action->tag = ACTION_TRANSITION_TO;
            action->data.transition_to.state = STATE_PAUSE;
            action->data.transition_to.payload.paused.pause.kind = OVERLAY_UPGRADE;
            break;
        case 'i':
            action->tag = ACTION_TRANSITION_TO;
            action->data.transition_to.state = STATE_PAUSE;
            action->data.transition_to.payload.paused.pause.kind = OVERLAY_STATS;
            break;
        case 'n':
            if (manager->is_manual_mode) {
                vehicle_manager_manual_next(manager);
            }
            break;
        case 'r':
            if (manager->is_manual_mode) {
                vehicle_manager_toggle_reverse(manager);
            }
            break;
        case KEY_LEFT:
            if (manager->is_manual_mode) {
                vehicle_manager_manual_move(
                  manager,
                  &session->parking,
                  (Move){ .drive_dir = drive_dir, .steer_dir = STEER_LEFT });
            }
            break;
        case KEY_RIGHT:
            if (manager->is_manual_mode) {
                vehicle_manager_manual_move(
                  manager,
                  &session->parking,
                  (Move){ .drive_dir = drive_dir, .steer_dir = STEER_RIGHT });
            }
            break;
        case KEY_UP:
            if (manager->is_manual_mode) {
                vehicle_manager_manual_move(
                  manager,
                  &session->parking,
                  (Move){ .drive_dir = drive_dir, .steer_dir = STEER_STRAIGHT });
            }
            break;
        default:
            break;
    }
}
