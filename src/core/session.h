#pragma once

#include "core/config/session_config.h"
#include "core/parking.h"

typedef struct {
    double satisfaction;
    double balance;
    int time;
} SessionState;

void session_state_init(SessionState* session_state, SessionConfig session_config);

typedef struct {
    SessionState session_state;
    Parking parking;
    Arena* arena;
} Session;

void session_init(Session* session, Arena* arena, SessionConfig session_config);

void session_cleanup(Session* session);
