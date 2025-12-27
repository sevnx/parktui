#pragma once

#include "core/config/level.h"
#include "core/map/map.h"
#include <stdint.h>

typedef struct {
    uint8_t frames_to_open_barrier;
    int16_t starting_balance;
    double starting_satisfaction;
    double random_event_occurrence_probability;
    Map* selected_map;
} SessionConfig;

void session_config_init_from_level(SessionConfig* session_config, Level level, Map* selected_map);
