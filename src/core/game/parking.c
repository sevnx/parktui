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
DEFINE_QUEUE(ParkingSlot, parking_slot)
DEFINE_QUEUE(EntryExitSlot, entry_exit_slot)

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

    // Init list for temp store and counting
    ParkingSlotQueue parking_slots;
    parking_slot_init_queue(&parking_slots);
    EntryExitSlotQueue entries;
    entry_exit_slot_init_queue(&entries);
    EntryExitSlotQueue exits;
    entry_exit_slot_init_queue(&exits);

    // Initialize every variable of the struct
    for (uint16_t x = 0; x < parking->map.size.height; x++) {
        for (uint16_t y = 0; y < parking->map.size.width; y++) {
            if (visited[x][y] != false) {
                continue;
            }

            // According to ParkingSlot & EntryExitSlot who separate indicator & barrier from slot,
            // special represent indicators & barriers respectively
            PositionQueue special_queue;
            position_init_queue(&special_queue);
            Slot slot = get_slot_flood_fill(
              temp_arena, &parking->map, visited, (Position){ .x = x, .y = y }, &special_queue);

            ParkingSlot* parking_slot = NULL;
            EntryExitSlot* entry_exit_slot = NULL;

            // Create slot & link cell to slot
            switch (parking->map.cells[x][y].type) {
                case PARKING_SLOT:
                case PARKING_SLOT_INDICATOR:
                    parking_slot = arena_alloc(arena, sizeof(ParkingSlot));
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
                        Position pos = position_dequeue(&special_queue);
                        parking_slot->indicator_positions[i] = pos;

                        // Cell
                        Cell* c = &parking->map.cells[pos.x][pos.y];
                        c->data.indicator.indicator = parking_slot;
                    }
                    parking_slot_enqueue(arena, &parking_slots, *parking_slot);
                    break;
                case ENTRY:
                    entry_exit_slot = arena_alloc(arena, sizeof(EntryExitSlot));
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
                        Position pos = position_dequeue(&special_queue);
                        entry_exit_slot->barrier_positions[i] = pos;

                        Cell* c = &parking->map.cells[pos.x][pos.y];
                        c->data.barrier.barrier = entry_exit_slot;
                    }
                    entry_exit_slot_enqueue(arena, &entries, *entry_exit_slot);
                    break;
                case EXIT:
                    entry_exit_slot = arena_alloc(arena, sizeof(EntryExitSlot));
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
                        Position pos = position_dequeue(&special_queue);
                        entry_exit_slot->barrier_positions[i] = pos;

                        Cell* c = &parking->map.cells[pos.x][pos.y];
                        c->data.barrier.barrier = entry_exit_slot;
                    }
                    entry_exit_slot_enqueue(arena, &exits, *entry_exit_slot);
                    break;
                case BARRIER:
                    // A barrier can be an EntrySlot or an ExitSlot. Take the first cellule's type
                    // of the slot to determine slot's type.
                    if (slot.position_count != 0) {
                        entry_exit_slot = arena_alloc(arena, sizeof(EntryExitSlot));
                        entry_exit_slot->slot = slot;
                        entry_exit_slot->barrier_position_count = (uint8_t)special_queue.size;
                        entry_exit_slot->barrier_positions =
                          arena_alloc(arena, special_queue.size * sizeof(Position));
                        for (int i = 0; i < entry_exit_slot->barrier_position_count; i++) {
                            Position pos = position_dequeue(&special_queue);
                            entry_exit_slot->barrier_positions[i] = pos;

                            Cell* c = &parking->map.cells[pos.x][pos.y];
                            c->data.barrier.barrier = entry_exit_slot;
                        }
                        switch (parking->map.cells[slot.positions[0].x][slot.positions[0].y].type) {
                            case ENTRY:
                                for (int i = 0; i < slot.position_count; i++) {
                                    Position pos = slot.positions[i];
                                    Cell* c = &parking->map.cells[pos.x][pos.y];
                                    c->data.entry.entry = entry_exit_slot;
                                }
                                entry_exit_slot_enqueue(arena, &entries, *entry_exit_slot);
                                break;
                            case EXIT:
                                for (int i = 0; i < slot.position_count; i++) {
                                    Position pos = slot.positions[i];
                                    Cell* c = &parking->map.cells[pos.x][pos.y];
                                    c->data.exit.exit = entry_exit_slot;
                                }
                                entry_exit_slot_enqueue(arena, &exits, *entry_exit_slot);
                                break;

                            case BARRIER:
                            case WALL:
                            case ROAD:
                            case TICKET_MACHINE:
                            case PARKING_SLOT_INDICATOR:
                            case PARKING_SLOT:
                            default:
                                assert(false);
                        }
                    }
                    break;
                case WALL:
                case ROAD:
                case TICKET_MACHINE:
                default:
                    break;
            }
        }
    }
    // alloc & add slots to parking
    parking->parking_slots = arena_alloc(arena, parking_slots.size * sizeof(ParkingSlot));
    parking->parking_slot_count = (uint8_t)parking_slots.size;
    parking->parking_slot_occupied_count = 0;
    int index = 0;
    while (!parking_slot_queue_is_empty(&parking_slots)) {
        parking->parking_slots[index] = parking_slot_dequeue(&parking_slots);
        assert(parking->parking_slots[index].slot.occupied == false);
        index++;
    }

    parking->entries = arena_alloc(arena, entries.size * sizeof(EntryExitSlot));
    parking->entry_count = (uint8_t)entries.size;
    index = 0;
    while (!entry_exit_slot_queue_is_empty(&entries)) {
        parking->entries[index] = entry_exit_slot_dequeue(&entries);
        index++;
    }

    parking->exits = arena_alloc(arena, exits.size * sizeof(EntryExitSlot));
    parking->exit_count = (uint8_t)exits.size;
    index = 0;
    while (!entry_exit_slot_queue_is_empty(&exits)) {
        parking->exits[index] = entry_exit_slot_dequeue(&exits);
        index++;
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
    position_init_queue(&slots);
    PositionQueue queue;
    position_init_queue(&queue);

    int8_t dx[] = { -1, 1, 0, 0 };
    int8_t dy[] = { 0, 0, -1, 1 };

    // Enqueue first
    position_enqueue(arena, &queue, start);
    visited[start.x][start.y] = true;

    CellType slot_type = map->cells[start.x][start.y].type;

    // Loops into queue
    while (!position_queue_is_empty(&queue)) {
        Position current = position_dequeue(&queue);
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

            if (visited[nx][ny] == false && is_same_group(slot_type, map->cells[nx][ny].type)) {
                visited[nx][ny] = true;
                position_enqueue(arena, &queue, (Position){ (uint16_t)nx, (uint16_t)ny });

                // Select Entry or Exit if start is BARRIER, first neighbor that isn't a BARRIER
                if (slot_type == BARRIER && map->cells[nx][ny].type != BARRIER) {
                    slot_type = map->cells[nx][ny].type;
                }
            }
        }
    }

    Slot slot;
    slot.occupied = false;
    slot.position_count = (uint8_t)slots.size;
    slot.positions = arena_alloc(arena, slot.position_count * sizeof(Position));

    for (int index = 0; index < slot.position_count; index++) {
        slot.positions[index] = position_dequeue(&slots);
    }
    return slot;
}
