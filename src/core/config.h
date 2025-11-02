#pragma once

#include "core/config/level.h"
#include <stdint.h>

typedef struct {
    uint8_t frames_per_second;
} GameConfig;

static const GameConfig DEFAULT_GAME_CONFIG = {
    .frames_per_second = 1,
};

typedef struct {
    Level level;
} SessionConfig;
