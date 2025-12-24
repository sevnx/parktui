#include "session.h"
#include "core/config/session_config.h"
#include "core/event/list.h"
#include "core/fsm/dialog.h"
#include "core/game/vehicle/manager.h"
#include <assert.h>
#include <stdlib.h>

void session_init(Session* session,
                  Arena* arena,
                  SessionConfig session_config,
                  const char* map_path) {
    assert(session != NULL);
    assert(session_config.starting_balance >= 0);
    assert(session_config.starting_satisfaction >= 0.0 &&
           session_config.starting_satisfaction <= 1.0);
    assert(arena != NULL);
    assert(map_path != NULL);

    session_state_init(&session->session_state, session_config);
    parking_init(arena, &session->parking, map_path);
    event_manager_init(&session->event_manager,
                       arena,
                       RANDOM_EVENTS,
                       RANDOM_EVENT_COUNT,
                       CONDITIONAL_EVENTS,
                       CONDITIONAL_EVENT_COUNT,
                       session_config.random_event_occurrence_probability);
    vehicle_manager_init(&session->vehicle_manager, arena, &session->session_state);
    vehicle_manager_load_models(&session->vehicle_manager);
    session->arena = arena;
}

Event* session_try_trigger_event(Session* session) {
    assert(session != NULL);

    EventManager* event_manager = &session->event_manager;

    Event* conditional_event =
      event_manager_try_trigger_conditional(event_manager, &session->session_state);
    if (conditional_event != NULL) {
        return conditional_event;
    }

    Event* random_event = event_manager_try_trigger_random(event_manager);
    if (random_event != NULL) {
        return random_event;
    }

    return NULL;
}

void session_cleanup(Session* session) {
    assert(session != NULL);

    vehicle_manager_cleanup(&session->vehicle_manager);

    arena_clear(session->arena);
}
