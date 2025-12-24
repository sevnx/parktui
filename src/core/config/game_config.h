#pragma once

#include <stdint.h>

#define GAME_CONFIG_MAX_PATH_LEN 256

typedef struct {
    uint8_t frames_per_second;
    char default_map_path[GAME_CONFIG_MAX_PATH_LEN];
} GameConfig;

extern const GameConfig DEFAULT_GAME_CONFIG;

/** Loads the game configuration from the environment variable or the default file */
GameConfig game_config_load();
