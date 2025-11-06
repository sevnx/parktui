#include "session.h"
#include "core/config/session_config.h"
#include <assert.h>
#include <stdlib.h>

void session_state_init(SessionState* session_state, SessionConfig session_config) {
    assert(session_state != NULL);

    session_state->satisfaction = session_config.starting_satisfaction;
    session_state->balance = session_config.starting_balance;
    session_state->time = 0;
}

void session_init(Session* session, SessionConfig session_config) {
    assert(session != NULL);
    assert(session_config.starting_balance >= 0);
    assert(session_config.starting_satisfaction >= 0.0 &&
           session_config.starting_satisfaction <= 1.0);

    session_state_init(&session->session_state, session_config);
}
