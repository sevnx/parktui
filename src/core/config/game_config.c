#include "game_config.h"
#include "lib/error/exit.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef enum {
    GAME_CONFIG_FRAMES_PER_SECOND,
    GAME_CONFIG_DEFAULT_MAP_PATH,
} GameConfigKey;

#define GAME_CONFIG_KEY_COUNT 2

static const char* GAME_CONFIG_KEY_NAMES[GAME_CONFIG_KEY_COUNT] = {
    [GAME_CONFIG_FRAMES_PER_SECOND] = "frames_per_second",
    [GAME_CONFIG_DEFAULT_MAP_PATH] = "default_map_path",
};

static const char COMMENT_PREFIX = '#';
static const char* FRAMES_PER_SECOND_PREFIX = "frames_per_second=";
static const char* DEFAULT_MAP_PATH_PREFIX = "default_map_path=";

static const char* GAME_CONFIG_DEFAULT_FILE_PATH = "resources/config/default.cfg";
static const char* GAME_CONFIG_ENV_VAR_NAME = "PARKTUI_GAME_CONFIG";

GameConfig game_config_load() {
    const char* file_path = getenv(GAME_CONFIG_ENV_VAR_NAME);
    if (file_path == NULL) {
        file_path = GAME_CONFIG_DEFAULT_FILE_PATH;
    }

    GameConfig config;
    FILE* file = fopen(file_path, "r");

    if (file == NULL) {
        EXIT_WITH_MESSAGE("Failed to open game configuration file: %s", file_path);
    }

    bool parsed_keys[GAME_CONFIG_KEY_COUNT] = {
        [GAME_CONFIG_FRAMES_PER_SECOND] = false,
        [GAME_CONFIG_DEFAULT_MAP_PATH] = false,
    };

    char line[512];
    while (fgets(line, sizeof(line), file) != NULL) {
        // Skip empty lines and comments
        if (line[0] == '\n' || line[0] == COMMENT_PREFIX || line[0] == '\r') {
            continue;
        }

        if (strncmp(line, FRAMES_PER_SECOND_PREFIX, strlen(FRAMES_PER_SECOND_PREFIX)) == 0) {
            int fps = 0;
            if (sscanf(line + strlen(FRAMES_PER_SECOND_PREFIX), "%d", &fps) == 1) {
                if (fps > 0 && fps <= 255) {
                    config.frames_per_second = (uint8_t)fps;
                    parsed_keys[GAME_CONFIG_FRAMES_PER_SECOND] = true;
                } else {
                    fclose(file);
                    EXIT_WITH_MESSAGE("Frames per second must be between 1 and 255");
                }
            } else {
                fclose(file);
                EXIT_WITH_MESSAGE("Failed to parse frames per second");
            }
        } else if (strncmp(line, DEFAULT_MAP_PATH_PREFIX, strlen(DEFAULT_MAP_PATH_PREFIX)) == 0) {
            char* path = line + strlen(DEFAULT_MAP_PATH_PREFIX);
            size_t path_len = strlen(path);
            if (path_len > 0 && path_len < GAME_CONFIG_MAX_PATH_LEN) {
                // Remove the trailing newline
                strncpy(config.default_map_path, path, path_len - 1);
                config.default_map_path[path_len - 1] = '\0';
                parsed_keys[GAME_CONFIG_DEFAULT_MAP_PATH] = true;
            } else {
                fclose(file);
                EXIT_WITH_MESSAGE("Failed to parse default map path");
            }
        }
    }

    fclose(file);

    for (size_t i = 0; i < GAME_CONFIG_KEY_COUNT; i++) {
        if (!parsed_keys[i]) {
            EXIT_WITH_MESSAGE("Missing required key: %s", GAME_CONFIG_KEY_NAMES[i]);
        }
    }

    return config;
}
