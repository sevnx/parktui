#include "session.h"
#include <assert.h>
#include <stdlib.h>

void session_state_init(SessionState* session_state, Level level) {
    assert(session_state != NULL);

    session_state->satisfaction = 0.5;
    session_state->time = 0;

    switch (level) {
        case LEVEL_NORMAL:
            session_state->balance = 5000.0;
            break;
        case LEVEL_NIGHTMARE:
            session_state->balance = 2000.0;
            break;
        case LEVEL_HELL:
            session_state->balance = 1000.0;
            break;
        case LEVEL_DEATH_SENTENCE:
            session_state->balance = 0.0;
            break;
    }
}

void session_init(Session* session, Level level) {
    assert(session != NULL);
    session_state_init(&session->session_state, level);
}
