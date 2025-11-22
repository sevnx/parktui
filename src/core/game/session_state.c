#include "session_state.h"
#include <assert.h>

void session_state_init(SessionState* session_state, SessionConfig session_config) {
    assert(session_state != NULL);

    session_state->satisfaction = session_config.starting_satisfaction;
    session_state->balance = session_config.starting_balance;
    session_state->time = 0;
}
