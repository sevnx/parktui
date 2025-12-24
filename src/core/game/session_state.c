#include "session_state.h"
#include <assert.h>

void session_state_init(SessionState* session_state, SessionConfig session_config) {
    assert(session_state != NULL);

    session_state->satisfaction = session_config.starting_satisfaction;
    session_state->balance = session_config.starting_balance;
    session_state->barrier_frame_to_open = session_config.barrier_frame_to_open;
    session_state->time = 0;
}

void session_state_apply_modifiers(SessionState* session_state,
                                   const SessionStateModifiers* modifiers) {
    assert(session_state != NULL);
    assert(modifiers != NULL);

    double new_satisfaction = session_state->satisfaction + modifiers->satisfaction;
    if (new_satisfaction < 0.0) {
        new_satisfaction = 0.0;
    } else if (new_satisfaction > 1.0) {
        new_satisfaction = 1.0;
    }
    session_state->satisfaction = new_satisfaction;

    session_state->balance += modifiers->balance;
}
