#pragma once

#include "core/config/session_config.h"
#include "core/event/manager.h"
#include "core/fsm/dialog.h"
#include "core/game/vehicle/manager.h"
#include "parking.h"

typedef struct {
    SessionState session_state;
    Parking parking;
    Arena* arena;
    EventManager event_manager;
    VehicleManager vehicle_manager;
} Session;

void session_init(Session* session,
                  Arena* arena,
                  SessionConfig session_config,
                  const char* map_path);

Event* session_try_trigger_event(Session* session);

void session_cleanup(Session* session);
