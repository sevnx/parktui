#include "parking.h"

bool is_same_group(CellType originType, CellType neighborType);
int flood_fill_group(Map* map,
                     uint8_t visited[][map->size.width],
                     Position startPosition,
                     Position* slotPositions);

void init_parking(Parking* parking, const char* filePath, Arena* arena) {
    load_map(&parking->map, filePath, arena);

    uint8_t parkingSlotCount = 0, entryCount = 0, exitCount = 0;
    uint8_t visited[parking->map.size.height][parking->map.size.width];

    for (uint16_t x = 0; x < parking->map.size.height; x++) {
        for (uint16_t y = 0; y < parking->map.size.width; y++) {
            Cell* cell = &parking->map.cell[x][y];

            if (cell->type == PARKING_SLOT || cell->type == PARKING_SLOT_INDICATOR ||
                cell->type == ENTRY || cell->type == EXIT) {
                visited[x][y] = 0;
            } else {
                visited[x][y] = 2;
            }
        }
    }

    for (uint16_t x = 0; x < parking->map.size.height; x++) {
        for (uint16_t y = 0; y < parking->map.size.width; y++) {
            if (visited[x][y] != 0) {
                continue;
            }

            Cell* cell = &parking->map.cell[x][y];
            flood_fill_group(&parking->map, visited, (Position){ .x = x, .y = y }, nullptr);

            if (cell->type == PARKING_SLOT || cell->type == PARKING_SLOT_INDICATOR) {
                parkingSlotCount++;
            } else if (cell->type == ENTRY) {
                entryCount++;
            } else if (cell->type == EXIT) {
                exitCount++;
            }
        }
    }

    parking->parkingSlot = arena_alloc(arena, parkingSlotCount * sizeof(Slot));
    parking->numberOfParkingSlot = parkingSlotCount;

    parking->entry = arena_alloc(arena, entryCount * sizeof(Slot));
    parking->numberOfEntry = entryCount;

    parking->exit = arena_alloc(arena, exitCount * sizeof(Slot));
    parking->numberOfExit = exitCount;

    for (uint16_t x = 0; x < parking->map.size.height; x++) {
        for (uint16_t y = 0; y < parking->map.size.width; y++) {
            if (visited[x][y] == 1) {
                visited[x][y] = 0;
            }
        }
    }

    uint8_t currentParkingSlot = 0, currentEntry = 0, currentExit = 0;

    for (uint16_t x = 0; x < parking->map.size.height; x++) {
        for (uint16_t y = 0; y < parking->map.size.width; y++) {
            if (visited[x][y] != 0) {
                continue;
            }

            Cell* cell = &parking->map.cell[x][y];

            Slot* slot = NULL;

            if (cell->type == PARKING_SLOT || cell->type == PARKING_SLOT_INDICATOR) {
                slot = &parking->parkingSlot[currentParkingSlot++];
            } else if (cell->type == ENTRY) {
                slot = &parking->entry[currentEntry++];
            } else if (cell->type == EXIT) {
                slot = &parking->exit[currentExit++];
            } else {
                continue;
            }

            slot->occupied = false;
            Position tempPositions[1000];
            int tempCount =
              flood_fill_group(&parking->map, visited, (Position){ .x = x, .y = y }, tempPositions);

            slot->positionCount = tempCount;
            slot->positions = arena_alloc(arena, tempCount * sizeof(Position));

            for (int i = 0; i < tempCount; i++) {
                slot->positions[i] = tempPositions[i];

                Position pos = tempPositions[i];
                Cell* c = &parking->map.cell[pos.x][pos.y];

                if (c->type == PARKING_SLOT) {
                    c->data.parking_slot.slot = slot;
                } else if (c->type == PARKING_SLOT_INDICATOR) {
                    c->data.indicator.indicator = slot;
                } else if (c->type == ENTRY) {
                    c->data.entry.entry = slot;
                } else if (c->type == EXIT) {
                    c->data.exit.exit = slot;
                }
            }
        }
    }
}

bool is_same_group(CellType originType, CellType neighborType) {
    if (originType == PARKING_SLOT || originType == PARKING_SLOT_INDICATOR) {
        return (neighborType == PARKING_SLOT || neighborType == PARKING_SLOT_INDICATOR);
    }
    if (originType == ENTRY) {
        return (neighborType == ENTRY);
    }
    if (originType == EXIT) {
        return (neighborType == EXIT);
    }
    return false;
}

int flood_fill_group(Map* map,
                     uint8_t visited[][map->size.width],
                     Position startPosition,
                     Position* slotPositions) {
    CellType slotType = map->cell[startPosition.x][startPosition.y].type;

    Position queue[1000];
    int queueStart = 0;
    int queueEnd = 0;
    int positionCount = 0;

    visited[startPosition.x][startPosition.y] = 1;
    queue[queueEnd++] = startPosition;

    while (queueStart < queueEnd) {
        Position current = queue[queueStart++];

        if (slotPositions != NULL) {
            slotPositions[positionCount] = current;
        }
        positionCount++;

        int8_t dx[] = { -1, 1, 0, 0 };
        int8_t dy[] = { 0, 0, -1, 1 };

        for (int i = 0; i < 4; i++) {
            int16_t nx = current.x + dx[i];
            int16_t ny = current.y + dy[i];

            if (nx < 0 || nx >= map->size.height || ny < 0 || ny >= map->size.width) {
                continue;
            }
            if (visited[nx][ny]) {
                continue;
            }

            Cell* neighbor = &map->cell[nx][ny];

            if (is_same_group(slotType, neighbor->type)) {
                visited[nx][ny] = 1;
                queue[queueEnd++] = (Position){ nx, ny };
            }
        }
    }

    return positionCount;
}
