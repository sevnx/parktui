#include "session.h"
#include "core/config/session_config.h"
#include "core/parking.h"
#include <assert.h>
#include <stdlib.h>

// TODO : place this in configuration
static const char* MAP_PATH = "resources/maps/default_map.txt";

void session_state_init(SessionState* session_state, SessionConfig session_config) {
    assert(session_state != NULL);

    session_state->satisfaction = session_config.starting_satisfaction;
    session_state->balance = session_config.starting_balance;
    session_state->time = 0;
}

void session_init(Session* session, Arena* arena, SessionConfig session_config) {
    assert(session != NULL);
    assert(session_config.starting_balance >= 0);
    assert(session_config.starting_satisfaction >= 0.0 &&
           session_config.starting_satisfaction <= 1.0);
    assert(arena != NULL);

    session_state_init(&session->session_state, session_config);
    parking_init(arena, &session->parking, MAP_PATH);
    session->arena = arena;
}

void session_cleanup(Session* session) {
    assert(session != NULL);

    arena_clear(session->arena);
}
