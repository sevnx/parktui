#include "session.h"
#include "core/config/session_config.h"
#include "core/event/list.h"
#include "core/game/vehicle/manager.h"
#include "core/upgrade/list.h"
#include <assert.h>
#include <stdlib.h>

#define RANDOM_EVENT_HOUR_CHECK_INTERVAL 4

void session_init(Session* session, Arena* arena, SessionConfig session_config) {
    assert(session != NULL);
    assert(arena != NULL);

    session_state_init(&session->session_state, session_config.base_modifiers);
    parking_init(arena, &session->parking, session_config.selected_map);
    event_manager_init(&session->event_manager,
                       arena,
                       RANDOM_EVENTS,
                       RANDOM_EVENT_COUNT,
                       CONDITIONAL_EVENTS,
                       CONDITIONAL_EVENT_COUNT);
    vehicle_manager_init(
      &session->vehicle_manager, arena, &session->session_state, session_config.is_manual_mode);
    vehicle_manager_load_models(&session->vehicle_manager, session_config.vehicle_model_directory);
    upgrade_manager_init(&session->upgrade_manager, arena, UPGRADES, UPGRADE_COUNT);
    session->arena = arena;
}

Event* session_try_trigger_event(Session* session) {
    assert(session != NULL);

    EventManager* event_manager = &session->event_manager;

    // It makes sense to always check conditional events every tick since they are not affected by
    // randomness.
    Event* conditional_event =
      event_manager_try_trigger_conditional(event_manager, &session->session_state);
    if (conditional_event != NULL) {
        return conditional_event;
    }

    if (session->session_state.time.hours % RANDOM_EVENT_HOUR_CHECK_INTERVAL != 0) {
        return NULL;
    } else {
        Event* random_event = event_manager_try_trigger_random(
          event_manager, session->session_state.modifiers.random_event_occurrence_probability);
        return random_event;
    }
}

void session_cleanup(Session* session) {
    assert(session != NULL);

    vehicle_manager_cleanup(&session->vehicle_manager);

    arena_clear(session->arena);
}
