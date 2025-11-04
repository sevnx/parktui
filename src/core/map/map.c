#include "map.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

void load_map(Map* map, const char* filePath, Arena* arena) {
    FILE* file = fopen(filePath, "r");

    if (!file) {
        return;
        // TODO : gérer la mauvaise ouverture du fichier
    }

    uint16_t width, height;
    if (fscanf(file, "%hu %hu\n", &width, &height) != 2) {
        fclose(file);
        return;
        // TODO : gérer le cas où les dimensions ne sont pas au début de fichier
    }

    map->size.width = width;
    map->size.height = height;

    map->cells = arena_alloc(arena, height * sizeof(Cell*));
    for (uint16_t x = 0; x < height; x++) {
        map->cells[x] = arena_alloc(arena, width * sizeof(Cell));
    }

    uint16_t x = 0, y = 0;

    int character;

    while ((character = fgetc(file)) != EOF && x < height) {

        if (character == '\n') {
            y = 0;
            x++;
            continue;
        }

        Cell* cell = &map->cells[x][y];

        switch (character) {
            case 'W':
                cell->type = WALL;
                break;

            case 'S':
                cell->type = PARKING_SLOT;
                cell->data.parking_slot.parkingSlot = NULL;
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
                int b2 = fgetc(file);
                int b3 = fgetc(file);

                cell->type = ROAD;

                // UTF-8 encoding of arrows : 0xE2 0x86 0x9X
                if (b2 == 0x86) {
                    switch (b3) {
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
