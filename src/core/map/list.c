#include "list.h"
#include "core/map/map.h"
#include "lib/collection/dynamic_array.h"
#include "lib/error/exit.h"
#include "lib/logger/logger.h"
#include <dirent.h>
#include <linux/limits.h>
#include <string.h>

static const char* MAP_LOAD_RESULT_MESSAGES[] = {
    [MAP_LOAD_RESULT_SUCCESS] = "SUCCESS",
    [MAP_LOAD_RESULT_FAILED_TO_OPEN_FILE] = "FAILED TO OPEN FILE",
    [MAP_LOAD_RESULT_FAILED_TO_PARSE_NAME] = "FAILED TO PARSE NAME",
    [MAP_LOAD_RESULT_NAME_TOO_LONG] = "NAME TOO LONG",
    [MAP_LOAD_RESULT_FAILED_TO_PARSE_DIMENSIONS] = "FAILED TO PARSE DIMENSIONS",
    [MAP_LOAD_RESULT_FAILED_TO_LOAD_MAP] = "FAILED TO LOAD MAP",
};

void map_list_load(MapArray* maps, const char* dir_path, Arena* arena) {
    LOG_TRACE("MAP - LOAD LIST | DIRECTORY %s", dir_path);
    DYNAMIC_ARRAY_INIT(*maps);

    DIR* dir = opendir(dir_path);
    if (dir == NULL) {
        EXIT_WITH_MESSAGE("Failed to open map directory: %s", dir_path);
    }

    struct dirent* entry;
    char filepath[PATH_MAX];
    while ((entry = readdir(dir)) != NULL) {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0)
            continue;

        snprintf(filepath, sizeof(filepath), "%s/%s", dir_path, entry->d_name);
        Map map;
        MapLoadResult result = map_load(&map, filepath, arena);
        if (result != MAP_LOAD_RESULT_SUCCESS) {
            LOG_ERROR("MAP - LOAD LIST | FAILED TO LOAD MAP: %s (%s)",
                      filepath,
                      MAP_LOAD_RESULT_MESSAGES[result]);
            continue;
        }
        DYNAMIC_ARRAY_PUSH(arena, *maps, map);
    }

    if (DYNAMIC_ARRAY_COUNT(*maps) == 0) {
        closedir(dir);
        EXIT_WITH_MESSAGE("No valid maps found in directory: %s", dir_path);
    }

    closedir(dir);
}
