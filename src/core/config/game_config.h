#pragma once

#include <linux/limits.h>
#include <stdint.h>

typedef struct {
    uint16_t frames_per_second;
    char map_directory[PATH_MAX];
    char vehicle_model_directory[PATH_MAX];
} GameConfig;

extern const GameConfig DEFAULT_GAME_CONFIG;

/** Loads the game configuration from the environment variable or the default file */
GameConfig game_config_load();
