#include "core/config/session_config.h"

typedef struct {
    double satisfaction;
    double balance;
    int time;
} SessionState;

void session_state_init(SessionState* session_state, SessionConfig session_config);

void session_state_apply_modifiers(SessionState* session_state, const SessionState* modifiers);
