#pragma once

#include "core/config/session_config.h"
#include "core/event/manager.h"
#include "core/game/vehicle/manager.h"
#include "core/upgrade/manager.h"
#include "parking.h"

typedef struct {
    SessionState session_state;
    Parking parking;
    Arena* arena;
    EventManager event_manager;
    VehicleManager vehicle_manager;
    UpgradeManager upgrade_manager;
} Session;

void session_init(Session* session, Arena* arena, SessionConfig session_config);

Event* session_try_trigger_event(Session* session);

void session_cleanup(Session* session);
