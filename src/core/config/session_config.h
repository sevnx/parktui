#pragma once

#include "core/config/level.h"
#include <stdint.h>

typedef struct {
    uint8_t barrier_frame_to_open;
    int16_t starting_balance;
    double starting_satisfaction;
    double random_event_occurrence_probability;
} SessionConfig;

void session_config_init_from_level(SessionConfig* session_config, Level level);
