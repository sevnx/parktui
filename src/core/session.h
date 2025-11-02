#pragma once

#include "core/config/level.h"

typedef struct {
    double satisfaction;
    double balance;
    int time;
} SessionState;

void session_state_init(SessionState* session_state, Level level);

typedef struct {
    SessionState session_state;
} Session;

void session_init(Session* session, Level level);
