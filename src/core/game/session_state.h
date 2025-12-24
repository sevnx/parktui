#include "core/config/session_config.h"

typedef struct {
    uint8_t barrier_frame_to_open;
    double satisfaction;
    double balance;
    int time;
} SessionState;

typedef struct {
    double satisfaction;
    double balance;
} SessionStateModifiers;

void session_state_init(SessionState* session_state, SessionConfig session_config);

void session_state_apply_modifiers(SessionState* session_state,
                                   const SessionStateModifiers* modifiers);
