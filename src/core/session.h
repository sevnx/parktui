#pragma once

#include "core/config/session_config.h"

typedef struct {
    double satisfaction;
    double balance;
    int time;
} SessionState;

void session_state_init(SessionState* session_state, SessionConfig session_config);

typedef struct {
    SessionState session_state;
} Session;

void session_init(Session* session, SessionConfig session_config);
