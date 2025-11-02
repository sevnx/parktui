#include "parking.h"

bool is_same_group(CellType originType, CellType neighborType);
uint8_t flood_fill_group(Map* map,
                         uint8_t visited[][map->size.width],
                         Position startPosition,
                         Position* slotPositions,
                         Position* specialPositions,
                         uint8_t* specialPositionCount);

void init_parking(Arena* arena, Parking* parking, const char* filePath) {
    load_map(&parking->map, filePath, arena);

    // Creating a copy of the map called visited to only treat the important cell (0), the ones that are visited (1) and the one that we don't want (2) are just passed
    uint8_t visited[parking->map.size.height][parking->map.size.width];

    for (uint16_t x = 0; x < parking->map.size.height; x++) {
        for (uint16_t y = 0; y < parking->map.size.width; y++) {
            Cell* cell = &parking->map.cell[x][y];
            switch (cell->type) {
                case PARKING_SLOT:
                case PARKING_SLOT_INDICATOR:
                case ENTRY:
                case EXIT:
                    visited[x][y] = 0;
                    break;
                case WALL:
                case ROAD:
                case BARRIER:
                case TICKETMACHINE:
                    visited[x][y] = 2;
                    break;
            }
        }
    }

    // Counting the number of place, entry and exit for initialization
    uint8_t parkingSlotCount = 0, entryCount = 0, exitCount = 0;

    for (uint16_t x = 0; x < parking->map.size.height; x++) {
        for (uint16_t y = 0; y < parking->map.size.width; y++) {
            if (visited[x][y] != 0) {
                continue;
            }

            Cell* cell = &parking->map.cell[x][y];
            flood_fill_group(
              &parking->map, visited, (Position){ .x = x, .y = y }, nullptr, nullptr, nullptr);

            switch (cell->type) {
                case PARKING_SLOT:
                case PARKING_SLOT_INDICATOR:
                    parkingSlotCount++;
                    break;
                case ENTRY:
                    entryCount++;
                    break;
                case EXIT:
                    exitCount++;
                    break;
            }
        }
    }

    // Init the tabs and variable based on counting
    parking->parkingSlot = arena_alloc(arena, parkingSlotCount * sizeof(ParkingSlot));
    parking->numberOfParkingSlot = parkingSlotCount;
    parking->numberOfParkingSlotOccupied = 0;

    parking->entry = arena_alloc(arena, entryCount * sizeof(EntryExitSlot));
    parking->numberOfEntry = entryCount;

    parking->exit = arena_alloc(arena, exitCount * sizeof(EntryExitSlot));
    parking->numberOfExit = exitCount;

    for (uint16_t x = 0; x < parking->map.size.height; x++) {
        for (uint16_t y = 0; y < parking->map.size.width; y++) {
            if (visited[x][y] == 1) {
                visited[x][y] = 0;
            }
        }
    }

    // Initialize every variable of the struct
    uint8_t currentParkingSlot = 0, currentEntry = 0, currentExit = 0;

    for (uint16_t x = 0; x < parking->map.size.height; x++) {
        for (uint16_t y = 0; y < parking->map.size.width; y++) {
            if (visited[x][y] != 0) {
                continue;
            }

            Cell* cell = &parking->map.cell[x][y];

            ParkingSlot* parkingSlot = NULL;
            EntryExitSlot* entryExitSlot = NULL;
            Slot* slot = NULL;

            switch (cell->type) {
                case PARKING_SLOT:
                case PARKING_SLOT_INDICATOR:
                    parkingSlot = &parking->parkingSlot[currentParkingSlot++];
                    break;
                case ENTRY:
                    entryExitSlot = &parking->entry[currentEntry++];
                    break;
                case EXIT:
                    entryExitSlot = &parking->exit[currentExit++];
                    break;
            }

            slot = arena_alloc(arena, sizeof(Slot));
            slot->occupied = false;
            if (parkingSlot) {
                parkingSlot->slot = *slot;
                parkingSlot->indicatorPositions = NULL;
                parkingSlot->indicatorPositionCount = 0;
            } else if (entryExitSlot) {
                entryExitSlot->slot = *slot;
                entryExitSlot->barrierPositions = NULL;
                entryExitSlot->barrierPositionCount = 0;
            }

            Position slotPositions[1000];
            Position specialPositions[1000];
            uint8_t slotPositionCount = 0;
            uint8_t specialPositionCount = 0;
            slotPositionCount = flood_fill_group(&parking->map,
                                                 visited,
                                                 (Position){ .x = x, .y = y },
                                                 slotPositions,
                                                 specialPositions,
                                                 &specialPositionCount);

            for (int i = 0; i < slotPositionCount; i++) {
                Position pos = slotPositions[i];
                Cell* c = &parking->map.cell[pos.x][pos.y];

                if (parkingSlot != NULL) {
                    c->data.parking_slot.parkingSlot = parkingSlot;
                } else if (entryExitSlot != NULL) {
                    if (c->type == ENTRY) {
                        c->data.entry.entry = entryExitSlot;
                    } else if (c->type == EXIT) {
                        c->data.exit.exit = entryExitSlot;
                    }
                }
            }

            for (int i = 0; i < specialPositionCount; i++) {
                Position pos = specialPositions[i];
                Cell* c = &parking->map.cell[pos.x][pos.y];

                if (parkingSlot != NULL) {
                    c->data.indicator.indicator = parkingSlot;
                } else if (entryExitSlot != NULL) {
                    c->data.barrier.barrier = entryExitSlot;
                }
            }

            if (parkingSlot != NULL) {
                parkingSlot->slot.positionCount = slotPositionCount;
                parkingSlot->slot.positions =
                  arena_alloc(arena, slotPositionCount * sizeof(Position));
                for (int i = 0; i < slotPositionCount; i++) {
                    parkingSlot->slot.positions[i] = slotPositions[i];
                }

                parkingSlot->indicatorPositionCount = specialPositionCount;
                if (specialPositionCount > 0) {
                    parkingSlot->indicatorPositions =
                      arena_alloc(arena, specialPositionCount * sizeof(Position));
                    for (int i = 0; i < specialPositionCount; i++) {
                        parkingSlot->indicatorPositions[i] = specialPositions[i];
                    }
                }
            } else if (entryExitSlot != NULL) {
                entryExitSlot->slot.positionCount = slotPositionCount;
                entryExitSlot->slot.positions =
                  arena_alloc(arena, slotPositionCount * sizeof(Position));
                for (int i = 0; i < slotPositionCount; i++) {
                    entryExitSlot->slot.positions[i] = slotPositions[i];
                }

                entryExitSlot->barrierPositionCount = specialPositionCount;
                if (specialPositionCount > 0) {
                    entryExitSlot->barrierPositions =
                      arena_alloc(arena, specialPositionCount * sizeof(Position));
                    for (int i = 0; i < specialPositionCount; i++) {
                        entryExitSlot->barrierPositions[i] = specialPositions[i];
                    }
                }
            }
        }
    }
}

bool is_same_group(CellType originType, CellType neighborType) {
    switch (originType) {
        case PARKING_SLOT:
        case PARKING_SLOT_INDICATOR:
            return (neighborType == PARKING_SLOT || neighborType == PARKING_SLOT_INDICATOR);

        case ENTRY:
            return (neighborType == ENTRY || neighborType == BARRIER);

        case EXIT:
            return (neighborType == EXIT || neighborType == BARRIER);

        case BARRIER:
            return (neighborType == ENTRY || neighborType == EXIT || neighborType == BARRIER);

        default:
            return false;
    }
}

uint8_t flood_fill_group(Map* map,
                         uint8_t visited[][map->size.width],
                         Position startPosition,
                         Position* slotPositions,
                         Position* specialPositions,
                         uint8_t* specialPositionCount) {
    CellType slotType = map->cell[startPosition.x][startPosition.y].type;

    Position queue[1000];
    uint8_t queueStart = 0;
    uint8_t queueEnd = 0;
    uint8_t positionCount = 0;
    uint8_t specialCount = 0;

    visited[startPosition.x][startPosition.y] = 1;
    queue[queueEnd++] = startPosition;

    while (queueStart < queueEnd) {
        Position current = queue[queueStart++];

        CellType currentType = map->cell[current.x][current.y].type;
        bool isSpecial = (currentType == PARKING_SLOT_INDICATOR || currentType == BARRIER);

        if (slotPositions != NULL || specialPositions != NULL) {
            if (isSpecial && specialPositions != NULL) {
                specialPositions[specialCount++] = current;
            } else if (!isSpecial && slotPositions != NULL) {
                slotPositions[positionCount++] = current;
            }
        } else {
            positionCount++;
        }

        int8_t dx[] = { -1, 1, 0, 0 };
        int8_t dy[] = { 0, 0, -1, 1 };

        for (int i = 0; i < 4; i++) {
            int16_t nx = current.x + dx[i];
            int16_t ny = current.y + dy[i];

            if (nx < 0 || nx >= map->size.height || ny < 0 || ny >= map->size.width) {
                continue;
            }
            Cell* neighbor = &map->cell[nx][ny];

            if (visited[nx][ny] == 0 || (visited[nx][ny] == 2 && neighbor->type == BARRIER)) {
                if (is_same_group(slotType, neighbor->type)) {
                    visited[nx][ny] = map->cell[nx][ny].type == BARRIER ? 2 : 1;
                    queue[queueEnd++] = (Position){ nx, ny };
                }
            }
        }
    }

    if (specialPositionCount != NULL) {
        *specialPositionCount = specialCount;
    }

    return positionCount;
}
