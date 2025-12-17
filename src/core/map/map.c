#include "map.h"
#include "lib/collection/dynamic_array.h"
#include "lib/error/exit.h"
#include "lib/logger/logger.h"

#include <assert.h>
#include <dirent.h>
#include <linux/limits.h>
#include <stdio.h>
#include <string.h>

static const char* MAP_LOAD_RESULT_MESSAGES[] = {
    [MAP_LOAD_RESULT_SUCCESS] = "SUCCESS",
    [MAP_LOAD_RESULT_FAILED_TO_OPEN_FILE] = "FAILED TO OPEN FILE",
    [MAP_LOAD_RESULT_FAILED_TO_PARSE_NAME] = "FAILED TO PARSE NAME",
    [MAP_LOAD_RESULT_NAME_TOO_LONG] = "NAME TOO LONG",
    [MAP_LOAD_RESULT_FAILED_TO_PARSE_DIMENSIONS] = "FAILED TO PARSE DIMENSIONS",
    [MAP_LOAD_RESULT_FAILED_TO_LOAD_MAP] = "FAILED TO LOAD MAP",
};

#define MAP_NAME_MAX_LENGTH 32

void map_load_list(MapArray* maps, const char* dir_path, Arena* arena) {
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
        EXIT_WITH_MESSAGE("No valid maps found in directory: %s", dir_path);
    }

    closedir(dir);
}

MapLoadResult map_load(Map* map, const char* file_path, Arena* arena) {
    FILE* file = fopen(file_path, "r");

    if (!file) {
        return MAP_LOAD_RESULT_FAILED_TO_OPEN_FILE;
    }

    const size_t BUFFER_SIZE = 256;
    char name[BUFFER_SIZE];
    if (fgets(name, BUFFER_SIZE, file) == NULL) {
        fclose(file);
        return MAP_LOAD_RESULT_FAILED_TO_PARSE_NAME;
    }

    size_t len = strlen(name);
    if (len > 0 && name[len - 1] == '\n') {
        name[len - 1] = '\0';
    }
    if (len > MAP_NAME_MAX_LENGTH) {
        fclose(file);
        return MAP_LOAD_RESULT_NAME_TOO_LONG;
    }
    map->name = arena_alloc(arena, sizeof(wchar_t) * (len + 1));
    mbstowcs(map->name, name, strlen(name) + 1);

    uint16_t width, height;
    if (fscanf(file, "%hu %hu", &width, &height) != 2) {
        fclose(file);
        return MAP_LOAD_RESULT_FAILED_TO_PARSE_DIMENSIONS;
    }

    map->size.width = width;
    map->size.height = height;

    map->cells = arena_alloc(arena, height * sizeof(Cell*));
    for (uint16_t x = 0; x < height; x++) {
        map->cells[x] = arena_alloc(arena, width * sizeof(Cell));
    }

    uint16_t x = 0, y = 0;

    int character;

    while ((character = fgetc(file)) == '\n') {
        continue;
    }
    if (character != EOF) {
        ungetc(character, file); // Put back the first non-newline character
    }

    while ((character = fgetc(file)) != EOF && x < height) {

        if (character == '\n') {
            y = 0;
            x++;
            continue;
        }

        Cell* cell = &map->cells[x][y];

        switch (character) {
            case ' ':
                cell->type = DECORATION;
                cell->data.decoration.decoration = DECORATION_EMPTY;
                break;
            case 'F':
                cell->type = DECORATION;
                cell->data.decoration.decoration = DECORATION_FLOWER;
                break;
            case 'W':
                cell->type = WALL;
                break;

            case 'S':
                cell->type = PARKING_SLOT;
                cell->data.parking_slot.parking_slot = NULL;
                break;

            case 'X':
                cell->type = PARKING_SLOT_INDICATOR;
                cell->data.indicator.indicator = NULL;
                break;

            case 'I':
                cell->type = ENTRY;
                cell->data.entry.entry = NULL;
                break;

            case 'O':
                cell->type = EXIT;
                cell->data.exit.exit = NULL;
                break;

            case 'T':
                cell->type = TICKET_MACHINE;
                break;
            case 'B':
                cell->type = BARRIER;
                cell->data.barrier.barrier = NULL;
                break;
            case 0xE2: { // Start of UTF-8 arrows (3 bytes)
                cell->type = ROAD;
                cell->data.road.occupied_by = SLOT_UNOCCUPIED;

                // UTF-8 encoding of arrows : 0xE2 0x86 0x9X
                if (fgetc(file) == 0x86) {
                    switch (fgetc(file)) {
                        case 0x90: // ←
                            cell->data.road.direction = WEST;
                            break;
                        case 0x91: // ↑
                            cell->data.road.direction = NORTH;
                            break;
                        case 0x92: // →
                            cell->data.road.direction = EAST;
                            break;
                        case 0x93: // ↓
                            cell->data.road.direction = SOUTH;
                            break;
                        case 0x96: // ↖
                            cell->data.road.direction = NORTH_WEST;
                            break;
                        case 0x97: // ↗
                            cell->data.road.direction = NORTH_EAST;
                            break;
                        case 0x98: // ↘
                            cell->data.road.direction = SOUTH_EAST;
                            break;
                        case 0x99: // ↙
                            cell->data.road.direction = SOUTH_WEST;
                            break;
                    }
                }
                break;
            }
        }
        y++;
    }
    fclose(file);
    return MAP_LOAD_RESULT_SUCCESS;
}

void map_reset_occupancy(Map* map) {
    for (uint16_t x = 0; x < map->size.height; x++) {
        for (uint16_t y = 0; y < map->size.width; y++) {
            // This only affects roads as everything else is linked to the parking
            if (map->cells[x][y].type == ROAD) {
                if (map->cells[x][y].data.road.occupied_by != SLOT_UNOCCUPIED) {
                    map->cells[x][y].data.road.occupied_by = SLOT_UNOCCUPIED;
                }
            }
        }
    }
}

bool map_is_position_valid(const Map* map, Position position) {
    return position.x >= 0 && position.y >= 0 && position.y < map->size.width &&
           position.x < map->size.height;
}

bool map_is_position_line_valid(const Map* map, PositionLine position_line) {
    return map_is_position_valid(map, position_line.start) &&
           map_is_position_valid(map, position_line.end);
}
