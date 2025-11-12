#include "parking.h"
#include "core/map/cell.h"
#include "core/utils/scratch_arena.h"
#include "lib/alloc/arena.h"

#include <assert.h>
#include <stdlib.h>

typedef enum { TO_VISIT, VISITED, IGNORED } VisitedState;

bool is_same_group(CellType origin_type, CellType neighbor_type);
void flood_fill_group(Map* map,
                      VisitedState** visited,
                      Position start_position,
                      Position* slot_positions,
                      uint8_t* slot_position_count,
                      Position* special_positions,
                      uint8_t* special_position_count);

void parking_init(Arena* arena, Parking* parking, const char* file_path) {
    load_map(&parking->map, file_path, arena);

    Arena* temp_arena = scratch_arena_get();
    VisitedState** visited =
      arena_alloc(temp_arena, parking->map.size.height * sizeof(VisitedState*));

    for (uint16_t i = 0; i < parking->map.size.height; i++) {
        visited[i] = arena_alloc(temp_arena, parking->map.size.width * sizeof(VisitedState));
    }

    // Set future slot to_visit
    for (uint16_t x = 0; x < parking->map.size.height; x++) {
        for (uint16_t y = 0; y < parking->map.size.width; y++) {
            switch (parking->map.cells[x][y].type) {
                case PARKING_SLOT:
                case PARKING_SLOT_INDICATOR:
                case ENTRY:
                case EXIT:
                    visited[x][y] = TO_VISIT;
                    break;
                case WALL:
                case ROAD:
                case BARRIER:
                case TICKET_MACHINE:
                    visited[x][y] = IGNORED;
                    break;
            }
        }
    }

    // Count the number of place, entry and exit for initialization
    uint8_t parking_slot_count = 0, entry_count = 0, exit_count = 0;
    for (uint16_t x = 0; x < parking->map.size.height; x++) {
        for (uint16_t y = 0; y < parking->map.size.width; y++) {
            if (visited[x][y] == TO_VISIT) {
                flood_fill_group(
                  &parking->map, visited, (Position){ .x = x, .y = y }, NULL, NULL, NULL, NULL);

                switch (parking->map.cells[x][y].type) {
                    case PARKING_SLOT:
                    case PARKING_SLOT_INDICATOR:
                        parking_slot_count++;
                        break;
                    case ENTRY:
                        entry_count++;
                        break;
                    case EXIT:
                        exit_count++;
                        break;
                    case WALL:
                    case ROAD:
                    case BARRIER:
                    case TICKET_MACHINE:
                    default:
                        assert(false);
                        break;
                }
            }
        }
    }

    // Init the tabs and variable based on counting
    parking->parking_slots = arena_alloc(arena, parking_slot_count * sizeof(ParkingSlot));
    parking->parking_slot_count = parking_slot_count;
    parking->parking_slot_occupied_count = 0;

    parking->entries = arena_alloc(arena, entry_count * sizeof(EntryExitSlot));
    parking->entry_count = entry_count;

    parking->exits = arena_alloc(arena, exit_count * sizeof(EntryExitSlot));
    parking->exit_count = exit_count;

    // Initialize every variable of the struct
    // Second visit
    for (uint16_t x = 0; x < parking->map.size.height; x++) {
        for (uint16_t y = 0; y < parking->map.size.width; y++) {
            if (visited[x][y] == VISITED) {
                visited[x][y] = TO_VISIT;
            }
        }
    }

    uint8_t current_parking_slot = 0, current_entry = 0, current_exit = 0;
    for (uint16_t x = 0; x < parking->map.size.height; x++) {
        for (uint16_t y = 0; y < parking->map.size.width; y++) {
            if (visited[x][y] != TO_VISIT) {
                continue;
            }

            ParkingSlot* parking_slot = NULL;
            EntryExitSlot* entry_exit_slot = NULL;

            switch (parking->map.cells[x][y].type) {
                case PARKING_SLOT:
                case PARKING_SLOT_INDICATOR:
                    parking_slot = &parking->parking_slots[current_parking_slot++];
                    parking_slot->slot.occupied = false;
                    parking_slot->indicator_positions = NULL;
                    parking_slot->indicator_position_count = 0;
                    break;
                case ENTRY:
                    entry_exit_slot = &parking->entries[current_entry++];
                    entry_exit_slot->slot.occupied = false;
                    entry_exit_slot->barrier_positions = NULL;
                    entry_exit_slot->barrier_position_count = 0;
                    break;
                case EXIT:
                    entry_exit_slot = &parking->exits[current_exit++];
                    entry_exit_slot->slot.occupied = false;
                    entry_exit_slot->barrier_positions = NULL;
                    entry_exit_slot->barrier_position_count = 0;
                    break;
                case WALL:
                case ROAD:
                case BARRIER:
                case TICKET_MACHINE:
                default:
                    break;
            }

            Position slot_positions[256];
            Position special_positions[256];
            uint8_t slot_position_count = 0;
            uint8_t special_position_count = 0;
            flood_fill_group(&parking->map,
                             visited,
                             (Position){ .x = x, .y = y },
                             slot_positions,
                             &slot_position_count,
                             special_positions,
                             &special_position_count);

            for (int i = 0; i < slot_position_count; i++) {
                Position pos = slot_positions[i];
                Cell* c = &parking->map.cells[pos.x][pos.y];

                if (parking_slot != NULL) {
                    c->data.parking_slot.parking_slot = parking_slot;
                } else if (entry_exit_slot != NULL) {
                    if (c->type == ENTRY) {
                        c->data.entry.entry = entry_exit_slot;
                    } else if (c->type == EXIT) {
                        c->data.exit.exit = entry_exit_slot;
                    }
                }
            }

            for (int i = 0; i < special_position_count; i++) {
                Position pos = special_positions[i];
                Cell* c = &parking->map.cells[pos.x][pos.y];

                if (parking_slot != NULL) {
                    c->data.indicator.indicator = parking_slot;
                } else if (entry_exit_slot != NULL) {
                    c->data.barrier.barrier = entry_exit_slot;
                }
            }

            if (parking_slot != NULL) {
                parking_slot->slot.position_count = slot_position_count;
                parking_slot->slot.positions =
                  arena_alloc(arena, slot_position_count * sizeof(Position));

                for (int i = 0; i < slot_position_count; i++) {
                    parking_slot->slot.positions[i] = slot_positions[i];
                }

                parking_slot->indicator_position_count = special_position_count;
                if (special_position_count > 0) {
                    parking_slot->indicator_positions =
                      arena_alloc(arena, special_position_count * sizeof(Position));
                    for (int i = 0; i < special_position_count; i++) {
                        parking_slot->indicator_positions[i] = special_positions[i];
                    }
                }
            } else if (entry_exit_slot != NULL) {
                entry_exit_slot->slot.position_count = slot_position_count;
                entry_exit_slot->slot.positions =
                  arena_alloc(arena, slot_position_count * sizeof(Position));

                for (int i = 0; i < slot_position_count; i++) {
                    entry_exit_slot->slot.positions[i] = slot_positions[i];
                }

                entry_exit_slot->barrier_position_count = special_position_count;
                if (special_position_count > 0) {
                    entry_exit_slot->barrier_positions =
                      arena_alloc(arena, special_position_count * sizeof(Position));
                    for (int i = 0; i < special_position_count; i++) {
                        entry_exit_slot->barrier_positions[i] = special_positions[i];
                    }
                }
            }
        }
    }
    arena_clear(temp_arena);
}

bool is_same_group(CellType origin_type, CellType neighbor_type) {
    switch (origin_type) {
        case PARKING_SLOT:
        case PARKING_SLOT_INDICATOR:
            return (neighbor_type == PARKING_SLOT || neighbor_type == PARKING_SLOT_INDICATOR);

        case ENTRY:
            return (neighbor_type == ENTRY || neighbor_type == BARRIER);

        case EXIT:
            return (neighbor_type == EXIT || neighbor_type == BARRIER);

        case BARRIER:
            return (neighbor_type == ENTRY || neighbor_type == EXIT || neighbor_type == BARRIER);

        case WALL:
        case ROAD:
        case TICKET_MACHINE:
        default:
            return false;
    }
}

void flood_fill_group(Map* map,
                      VisitedState** visited,
                      Position start_position,
                      Position* slot_positions,
                      uint8_t* slot_position_count,
                      Position* special_positions,
                      uint8_t* special_position_count) {
    int8_t dx[] = { -1, 1, 0, 0 };
    int8_t dy[] = { 0, 0, -1, 1 };

    Position queue[256];
    uint8_t queue_start = 0;
    uint8_t queue_end = 0;
    uint8_t position_count = 0;
    uint8_t special_count = 0;

    visited[start_position.x][start_position.y] = VISITED;
    queue[queue_end++] = start_position;
    while (queue_start < queue_end) {
        Position current = queue[queue_start++];

        CellType current_type = map->cells[current.x][current.y].type;

        bool is_special = (current_type == PARKING_SLOT_INDICATOR || current_type == BARRIER);
        if (slot_positions == NULL && special_positions == NULL) {
            position_count++;
        } else if (is_special && special_positions != NULL) {
            special_positions[special_count++] = current;
        } else if (!is_special && slot_positions != NULL) {
            slot_positions[position_count++] = current;
        }

        for (int i = 0; i < 4; i++) {
            int16_t nx = current.x + dx[i];
            int16_t ny = current.y + dy[i];

            if (nx < 0 || nx >= map->size.height || ny < 0 || ny >= map->size.width) {
                continue;
            }

            CellType neighbor_type = map->cells[nx][ny].type;
            if ((visited[nx][ny] == TO_VISIT ||
                 (visited[nx][ny] == IGNORED && neighbor_type == BARRIER)) &&
                is_same_group(map->cells[start_position.x][start_position.y].type, neighbor_type)) {
                visited[nx][ny] = (neighbor_type == BARRIER) ? IGNORED : TO_VISIT;
                queue[queue_end++] = (Position){ nx, ny };
            }
        }
    }

    if (special_position_count != NULL) {
        *special_position_count = special_count;
    }

    if (slot_position_count != NULL) {
        *slot_position_count = position_count;
    }
}
