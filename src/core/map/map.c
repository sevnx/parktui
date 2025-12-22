#include "map.h"
#include "lib/error/exit.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

void map_load(Map* map, const char* file_path, Arena* arena) {
    FILE* file = fopen(file_path, "r");

    if (!file) {
        EXIT_WITH_MESSAGE("Failed to open map file: %s", file_path);
    }

    uint16_t width, height;
    if (fscanf(file, "%hu %hu", &width, &height) != 2) {
        fclose(file);
        EXIT_WITH_MESSAGE("Failed to parse map dimensions: %s", file_path);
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
}

bool map_is_position_valid(Map* map, Position position) {
    return position.x >= 0 && position.y >= 0 && position.y < map->size.width &&
           position.x < map->size.height;
}

bool map_is_position_line_valid(Map* map, PositionLine position_line) {
    return map_is_position_valid(map, position_line.start) &&
           map_is_position_valid(map, position_line.end);
}
