#pragma once

#include "core/config/session_config.h"
#include "core/fsm/dialog.h"
#include "parking.h"

typedef struct {
    SessionState session_state;
    Parking parking;
    Arena* arena;
} Session;

void session_init(Session* session, Arena* arena, SessionConfig session_config);

void session_cleanup(Session* session);
