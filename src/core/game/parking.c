#include "parking.h"
#include "core/map/cell.h"
#include "core/map/slot.h"
#include "core/utils/scratch_arena.h"
#include "lib/alloc/arena.h"
#include "lib/collection/queue.h"
#include "lib/coords/position.h"

#include <assert.h>
#include <stdint.h>
#include <stdlib.h>

DEFINE_QUEUE(Position, position)

Slot get_slot_flood_fill(
  Arena* arena, Map* map, bool** visited, Position start, PositionQueue* specials);

void parking_init(Arena* arena, Parking* parking, const char* file_path) {
    load_map(&parking->map, file_path, arena);

    Arena* temp_arena = scratch_arena_get();
    bool** visited = arena_alloc(temp_arena, parking->map.size.height * sizeof(bool*));

    for (uint16_t i = 0; i < parking->map.size.height; i++) {
        visited[i] = arena_alloc(temp_arena, parking->map.size.width * sizeof(bool));
    }

    // Set future slot to_visit
    for (uint16_t x = 0; x < parking->map.size.height; x++) {
        for (uint16_t y = 0; y < parking->map.size.width; y++) {
            switch (parking->map.cells[x][y].type) {
                case PARKING_SLOT:
                case PARKING_SLOT_INDICATOR:
                case ENTRY:
                case EXIT:
                case BARRIER:
                    visited[x][y] = false;
                    break;
                case WALL:
                case ROAD:
                case TICKET_MACHINE:
                    visited[x][y] = true;
                    break;
            }
        }
    }

    // Count the number of place, entry and exit for initialization
    uint8_t parking_slot_count = 0, entry_count = 0, exit_count = 0;
    for (uint16_t x = 0; x < parking->map.size.height; x++) {
        for (uint16_t y = 0; y < parking->map.size.width; y++) {
            if (visited[x][y] == false) {
                get_slot_flood_fill(
                  temp_arena, &parking->map, visited, (Position){ .x = x, .y = y }, NULL);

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
                    case BARRIER:
                        break;
                    case WALL:
                    case ROAD:
                    case TICKET_MACHINE:
                    default:
                        assert(false);
                        break;
                }
                visited[x][y] = false;
            }
        }
    }
    for (uint16_t x = 0; x < parking->map.size.height; x++) {
        for (uint16_t y = 0; y < parking->map.size.width; y++) {
            if (visited[x][y] == true) {
                visited[x][y] = false;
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
    uint8_t current_parking_slot = 0, current_entry = 0, current_exit = 0;
    for (uint16_t x = 0; x < parking->map.size.height; x++) {
        for (uint16_t y = 0; y < parking->map.size.width; y++) {
            if (visited[x][y] != false) {
                continue;
            }

            PositionQueue special_queue;
            init_queue(&special_queue);
            Slot slot = get_slot_flood_fill(
              temp_arena, &parking->map, visited, (Position){ .x = x, .y = y }, &special_queue);

            ParkingSlot* parking_slot = NULL;
            EntryExitSlot* entry_exit_slot = NULL;

            // Create slot & link cell to slot
            switch (parking->map.cells[x][y].type) {
                case PARKING_SLOT:
                case PARKING_SLOT_INDICATOR:
                    parking_slot = &parking->parking_slots[current_parking_slot++];
                    parking_slot->slot = slot;
                    for (int i = 0; i < slot.position_count; i++) {
                        Position pos = slot.positions[i];
                        Cell* c = &parking->map.cells[pos.x][pos.y];
                        c->data.parking_slot.parking_slot = parking_slot;
                    }
                    parking_slot->indicator_position_count = (uint8_t)special_queue.size;
                    parking_slot->indicator_positions =
                      arena_alloc(arena, special_queue.size * sizeof(Position));
                    for (int i = 0; i < parking_slot->indicator_position_count; i++) {
                        Position pos = position_dequeue(&special_queue)->data;
                        parking_slot->indicator_positions[i] = pos;

                        // Cell
                        Cell* c = &parking->map.cells[pos.x][pos.y];
                        c->data.indicator.indicator = parking_slot;
                    }

                    break;
                case ENTRY:
                    entry_exit_slot = &parking->exits[current_entry++];
                    entry_exit_slot->slot = slot;
                    for (int i = 0; i < slot.position_count; i++) {
                        Position pos = slot.positions[i];
                        Cell* c = &parking->map.cells[pos.x][pos.y];
                        c->data.entry.entry = entry_exit_slot;
                    }
                    entry_exit_slot->barrier_position_count = (uint8_t)special_queue.size;
                    entry_exit_slot->barrier_positions = arena_alloc(
                      arena, entry_exit_slot->barrier_position_count * sizeof(Position));
                    for (int i = 0; i < entry_exit_slot->barrier_position_count; i++) {
                        Position pos = position_dequeue(&special_queue)->data;
                        entry_exit_slot->barrier_positions[i] = pos;

                        Cell* c = &parking->map.cells[pos.x][pos.y];
                        c->data.barrier.barrier = entry_exit_slot;
                    }
                    break;
                case EXIT:
                    entry_exit_slot = &parking->exits[current_exit++];
                    entry_exit_slot->slot = slot;
                    for (int i = 0; i < slot.position_count; i++) {
                        Position pos = slot.positions[i];
                        Cell* c = &parking->map.cells[pos.x][pos.y];
                        c->data.exit.exit = entry_exit_slot;
                    }
                    entry_exit_slot->barrier_position_count = (uint8_t)special_queue.size;
                    entry_exit_slot->barrier_positions =
                      arena_alloc(arena, special_queue.size * sizeof(Position));
                    for (int i = 0; i < entry_exit_slot->barrier_position_count; i++) {
                        Position pos = position_dequeue(&special_queue)->data;
                        entry_exit_slot->barrier_positions[i] = pos;

                        Cell* c = &parking->map.cells[pos.x][pos.y];
                        c->data.barrier.barrier = entry_exit_slot;
                    }
                    break;
                case WALL:
                case ROAD:
                case BARRIER:
                case TICKET_MACHINE:
                default:
                    break;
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

Slot get_slot_flood_fill(
  Arena* arena, Map* map, bool** visited, Position start, PositionQueue* specials) {
    PositionQueue slots;
    init_queue(&slots);
    PositionQueue queue;
    init_queue(&queue);

    int8_t dx[] = { -1, 1, 0, 0 };
    int8_t dy[] = { 0, 0, -1, 1 };

    // Enqueue first
    position_enqueue(arena, &queue, start);
    visited[start.x][start.y] = true;

    // Loops into queue
    while (!position_queue_is_empty(&queue)) {
        Position current = position_dequeue(&queue)->data;
        if (map->cells[current.x][current.y].type == PARKING_SLOT_INDICATOR ||
            map->cells[current.x][current.y].type == BARRIER) {
            if (specials != NULL) {
                position_enqueue(arena, specials, current);
            }
        } else {
            position_enqueue(arena, &slots, current);
        }

        // Enqueue neighbor if same type
        for (int i = 0; i < 4; i++) {
            int16_t nx = (int16_t)current.x + dx[i];
            int16_t ny = (int16_t)current.y + dy[i];

            if (nx < 0 || ny < 0 || nx >= map->size.height || ny >= map->size.width) {
                continue;
            }

            if (visited[nx][ny] == false &&
                is_same_group(map->cells[start.x][start.y].type, map->cells[nx][ny].type)) {
                visited[nx][ny] = true;
                position_enqueue(arena, &queue, (Position){ (uint16_t)nx, (uint16_t)ny });
            }
        }
    }

    Slot slot;
    slot.occupied = false;
    slot.position_count = (uint8_t)slots.size;
    slot.positions = arena_alloc(arena, slot.position_count * sizeof(Position));

    for (int index = 0; index < slots.size; index++) {
        slot.positions[index] = position_dequeue(&slots)->data;
    }
    return slot;
}
