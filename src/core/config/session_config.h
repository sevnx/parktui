#pragma once

#include "core/config/level.h"
#include "core/map/map.h"
#include <stdint.h>

typedef struct {
    Level level;
    Map* selected_map;
} SessionConfig;

void session_config_init_from_level(SessionConfig* session_config, Level level, Map* selected_map);
