#include "core/config/session_config.h"

typedef struct {
    uint8_t frames_to_open_barrier;
    double satisfaction;
    double balance;
    uint32_t time;
} SessionState;

typedef struct {
    double satisfaction;
    double balance;
} SessionStateModifiers;

void session_state_init(SessionState* session_state, SessionConfig session_config);

void session_state_apply_modifiers(SessionState* session_state,
                                   const SessionStateModifiers* modifiers);
