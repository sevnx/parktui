#include "map.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

void load_map(Map* map, const char* filePath, Arena* arena) {
    FILE* file;

    file = fopen(filePath, "r");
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

    int character;

    map->size.width = width;
    map->size.height = height;

    map->cell = arena_alloc(arena, height * sizeof(Cell*));
    for (uint16_t x = 0; x < height; x++) {
        map->cell[x] = arena_alloc(arena, width * sizeof(Cell));
    }

    uint16_t x = 0, y = 0;

    while ((character = fgetc(file)) != EOF && x < height) {

        if (character == '\n') {
            y = 0;
            x++;
            continue;
        }

        Cell* cell = &map->cell[x][y];

        switch (character) {
            case 'W':
                cell->type = WALL;
                cell->data.wall.unused = 0;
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
                cell->type = TICKETMACHINE;
                cell->data.ticket_machine.unused = 0;
                break;
            case 'B':
                cell->type = BARRIER;
                cell->data.barrier.barrier = NULL;
                break;
            case 0xE2: { // Début d'une flèche UTF-8 (3 bytes)
                int b2 = fgetc(file);
                int b3 = fgetc(file);

                cell->type = ROAD;
                Direction* dirs = NULL;
                uint8_t count = 0;

                // Les flèches sont encodées en UTF-8 : 0xE2 0x86 0x9X
                if (b2 == 0x86) {
                    switch (b3) {
                        case 0x90: // ←
                            dirs = arena_alloc(arena, sizeof(Direction));
                            dirs[0] = LEFT;
                            count = 1;
                            break;
                        case 0x91: // ↑
                            dirs = arena_alloc(arena, sizeof(Direction));
                            dirs[0] = UP;
                            count = 1;
                            break;
                        case 0x92: // →
                            dirs = arena_alloc(arena, sizeof(Direction));
                            dirs[0] = RIGHT;
                            count = 1;
                            break;
                        case 0x93: // ↓
                            dirs = arena_alloc(arena, sizeof(Direction));
                            dirs[0] = DOWN;
                            count = 1;
                            break;
                        case 0x96: // ↖
                            dirs = arena_alloc(arena, 2 * sizeof(Direction));
                            dirs[0] = UP;
                            dirs[1] = LEFT;
                            count = 2;
                            break;
                        case 0x97: // ↗
                            dirs = arena_alloc(arena, 2 * sizeof(Direction));
                            dirs[0] = UP;
                            dirs[1] = RIGHT;
                            count = 2;
                            break;
                        case 0x98: // ↘
                            dirs = arena_alloc(arena, 2 * sizeof(Direction));
                            dirs[0] = DOWN;
                            dirs[1] = RIGHT;
                            count = 2;
                            break;
                        case 0x99: // ↙
                            dirs = arena_alloc(arena, 2 * sizeof(Direction));
                            dirs[0] = DOWN;
                            dirs[1] = LEFT;
                            count = 2;
                            break;
                    }
                }

                cell->data.road.directions = dirs;
                cell->data.road.directionCount = count;
                break;
            }
        }
        y++;
    }
    fclose(file);
}
