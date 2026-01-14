#include "game_config.h"
#include "lib/error/exit.h"
#include <dirent.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef enum {
    CONFIG_FRAMES_PER_SECOND,
    CONFIG_MAP_DIRECTORY,
    CONFIG_VEHICLE_MODEL_DIRECTORY,
} ConfigKey;

#define CONFIG_KEY_COUNT 3

static const char* CONFIG_KEY_NAMES[CONFIG_KEY_COUNT] = {
    [CONFIG_FRAMES_PER_SECOND] = "frames_per_second",
    [CONFIG_MAP_DIRECTORY] = "map_directory",
    [CONFIG_VEHICLE_MODEL_DIRECTORY] = "vehicle_model_directory",
};

static const char COMMENT_PREFIX = '#';

static const char* GAME_CONFIG_DEFAULT_FILE_PATH = "resources/config/default.cfg";
static const char* GAME_CONFIG_ENV_VAR_NAME = "PARKTUI_GAME_CONFIG";

int32_t find_first_whitespace(const char* str, size_t length);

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

    bool parsed_keys[CONFIG_KEY_COUNT] = {
        [CONFIG_FRAMES_PER_SECOND] = false,
        [CONFIG_MAP_DIRECTORY] = false,
        [CONFIG_VEHICLE_MODEL_DIRECTORY] = false,
    };

    char line[512];
    while (fgets(line, sizeof(line), file) != NULL) {
        // Skip empty lines and comments
        if (line[0] == '\n' || line[0] == COMMENT_PREFIX || line[0] == '\r') {
            continue;
        }

        if (strncmp(line,
                    CONFIG_KEY_NAMES[CONFIG_FRAMES_PER_SECOND],
                    strlen(CONFIG_KEY_NAMES[CONFIG_FRAMES_PER_SECOND])) == 0) {
            const char* frame_key = CONFIG_KEY_NAMES[CONFIG_FRAMES_PER_SECOND];
            int fps = 0;

            if (line[strlen(frame_key)] == '=' &&
                sscanf(line + strlen(frame_key) + 1, "%d", &fps) == 1) {
                if (fps > 0 && fps <= UINT16_MAX) {
                    config.frames_per_second = (uint16_t)fps;
                    parsed_keys[CONFIG_FRAMES_PER_SECOND] = true;
                } else {
                    fclose(file);
                    EXIT_WITH_MESSAGE("Frames per second must be between 1 and %u", UINT16_MAX);
                }
            } else {
                fclose(file);
                EXIT_WITH_MESSAGE("Failed to parse frames per second");
            }
        } else if (strncmp(line,
                           CONFIG_KEY_NAMES[CONFIG_MAP_DIRECTORY],
                           strlen(CONFIG_KEY_NAMES[CONFIG_MAP_DIRECTORY])) == 0) {
            const char* map_key = CONFIG_KEY_NAMES[CONFIG_MAP_DIRECTORY];

            char* path = line + strlen(map_key) + 1;
            size_t path_len = strlen(path);
            if (line[strlen(map_key)] == '=' && path_len > 0 && path_len < PATH_MAX) {
                int32_t whitespace_index = find_first_whitespace(path, path_len);
                if (whitespace_index == -1) {
                    whitespace_index = (int32_t)path_len;
                }
                strncpy(config.map_directory, path, (size_t)(whitespace_index));
                config.map_directory[whitespace_index] = '\0';

                DIR* dir = opendir(config.map_directory);
                if (dir == NULL) {
                    fclose(file);
                    EXIT_WITH_MESSAGE("Map directory does not exist or is not accessible: %s",
                                      path);
                }
                closedir(dir);

                parsed_keys[CONFIG_MAP_DIRECTORY] = true;
            } else {
                fclose(file);
                EXIT_WITH_MESSAGE("Failed to parse default map path");
            }
        } else if (strncmp(line,
                           CONFIG_KEY_NAMES[CONFIG_VEHICLE_MODEL_DIRECTORY],
                           strlen(CONFIG_KEY_NAMES[CONFIG_VEHICLE_MODEL_DIRECTORY])) == 0) {
            const char* vehicle_key = CONFIG_KEY_NAMES[CONFIG_VEHICLE_MODEL_DIRECTORY];

            char* path = line + strlen(vehicle_key) + 1;
            size_t path_len = strlen(path);
            if (line[strlen(vehicle_key)] == '=' && path_len > 0 && path_len < PATH_MAX) {
                int32_t whitespace_index = find_first_whitespace(path, path_len);
                if (whitespace_index == -1) {
                    whitespace_index = (int32_t)path_len;
                }
                strncpy(config.vehicle_model_directory, path, (size_t)(whitespace_index));
                config.vehicle_model_directory[whitespace_index] = '\0';

                DIR* dir = opendir(config.vehicle_model_directory);
                if (dir == NULL) {
                    fclose(file);
                    EXIT_WITH_MESSAGE(
                      "Vehicle model directory does not exist or is not accessible: %s", path);
                }
                closedir(dir);

                parsed_keys[CONFIG_VEHICLE_MODEL_DIRECTORY] = true;
            } else {
                fclose(file);
                EXIT_WITH_MESSAGE("Failed to parse vehicle model directory path");
            }
        }
    }

    fclose(file);

    for (size_t i = 0; i < CONFIG_KEY_COUNT; i++) {
        if (!parsed_keys[i]) {
            EXIT_WITH_MESSAGE("Missing required key: %s", CONFIG_KEY_NAMES[i]);
        }
    }

    return config;
}

int32_t find_first_whitespace(const char* str, size_t length) {
    for (int32_t i = 0; i < (int32_t)length; i++) {
        char c = str[i];
        if (c == ' ' || c == '\t' || c == '\n' || c == '\r') {
            return i;
        }
    }
    return -1;
}
