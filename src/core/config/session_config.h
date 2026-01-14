#pragma once

#include "core/config/level.h"
#include "core/game/session_state.h"
#include "core/map/map.h"
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    SessionModifiers base_modifiers;
    Map* selected_map;
    bool is_manual_mode;
    const char* vehicle_model_directory;
} SessionConfig;

void session_config_init(SessionConfig* session_config,
                         Level level,
                         Map* selected_map,
                         const char* vehicle_model_directory);
