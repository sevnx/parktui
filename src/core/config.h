#pragma once

#include <stdint.h>

typedef struct {
    uint16_t frames_per_second;
} GameConfig;

static const GameConfig DEFAULT_GAME_CONFIG = {
    .frames_per_second = 1,
};
