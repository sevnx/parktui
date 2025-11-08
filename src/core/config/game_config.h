#pragma once

#include <stdint.h>

typedef struct {
    uint8_t frames_per_second;
} GameConfig;

extern const GameConfig DEFAULT_GAME_CONFIG;
