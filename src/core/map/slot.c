#include "slot.h"
#include "lib/logger/logger.h"
#include <stdint.h>

PositionLine parking_get_parking_slot_front(ParkingSlot* slot) {
    // With how a parking slot is defined, the front simply is the adjacent position to the
    // indicator, also all parking slots are horizontal, so this can be done
    Position indicator_position = slot->indicator_positions[0];

    // Find the min and max x positions of the barrier positions
    uint16_t min_x = UINT16_MAX;
    uint16_t max_x = 0;
    for (int index = 0; index < slot->indicator_position_count; index++) {
        Position pos = slot->indicator_positions[index];
        if (pos.x < min_x) {
            min_x = pos.x;
        }
        if (pos.x > max_x) {
            max_x = pos.x;
        }
    }

    if (slot->orientation == SLOT_ORIENTATION_EAST) {
        // SLOT then INDICATOR (-1 to get the front)
        Position start = (Position){ .x = min_x, .y = indicator_position.y - 1 };
        Position end = (Position){ .x = max_x, .y = indicator_position.y - 1 };
        return (PositionLine){ .start = start, .end = end };
    } else if (slot->orientation == SLOT_ORIENTATION_WEST) {
        // INDICATOR then SLOT (+1 to get the front)
        Position start = (Position){ .x = max_x, .y = indicator_position.y + 1 };
        Position end = (Position){ .x = min_x, .y = indicator_position.y + 1 };
        return (PositionLine){ .start = start, .end = end };
    } else {
        LOG_CRITICAL("Parking slot is not horizontal");
    }
}

PositionLine parking_get_entry_slot_front(EntryExitSlot* slot) {
    // With how a entry is defined, the front simply is the adjacent position to the
    // barrier, also all entry/exit slots are vertical, so this can be done
    Position barrier_position = slot->barrier_positions[0];

    // Find the min and max x positions of the barrier positions
    uint16_t min_x = UINT16_MAX;
    uint16_t max_x = 0;
    for (int index = 0; index < slot->barrier_position_count; index++) {
        Position pos = slot->barrier_positions[index];
        if (pos.x < min_x) {
            min_x = pos.x;
        }
        if (pos.x > max_x) {
            max_x = pos.x;
        }
    }

    if (slot->orientation == SLOT_ORIENTATION_EAST) {
        // BARRIER then SLOT (-1 to get the front)
        Position start = (Position){ .x = min_x, .y = barrier_position.y - 1 };
        Position end = (Position){ .x = max_x, .y = barrier_position.y - 1 };
        return (PositionLine){ .start = start, .end = end };
    } else if (slot->orientation == SLOT_ORIENTATION_WEST) {
        // SLOT then BARRIER (+1 to get the front)
        Position start = (Position){ .x = max_x, .y = barrier_position.y + 1 };
        Position end = (Position){ .x = min_x, .y = barrier_position.y + 1 };
        return (PositionLine){ .start = start, .end = end };
    }

    LOG_CRITICAL("Entry/exit slot is not vertical");
}

PositionLine parking_get_exit_slot_front(EntryExitSlot* slot) {
    uint16_t min_x = slot->slot.positions[0].x;
    uint16_t max_x = slot->slot.positions[0].x;
    for (int index = 1; index < slot->slot.position_count; index++) {
        Position pos = slot->slot.positions[index];
        if (pos.x < min_x) {
            min_x = pos.x;
        }
        if (pos.x > max_x) {
            max_x = pos.x;
        }
    }

    if (slot->orientation == SLOT_ORIENTATION_EAST) {
        // Lowest Y position
        uint16_t lowest_y = UINT16_MAX;
        for (int index = 0; index < slot->slot.position_count; index++) {
            Position pos = slot->slot.positions[index];
            if (pos.y < lowest_y) {
                lowest_y = pos.y;
            }
        }
        return (PositionLine){ .start = (Position){ .x = min_x, .y = lowest_y },
                               .end = (Position){ .x = max_x, .y = lowest_y } };
    } else if (slot->orientation == SLOT_ORIENTATION_WEST) {
        // Highest Y position
        uint16_t highest_y = 0;
        for (int index = 0; index < slot->slot.position_count; index++) {
            Position pos = slot->slot.positions[index];
            if (pos.y > highest_y) {
                highest_y = pos.y;
            }
        }
        return (PositionLine){ .start = (Position){ .x = min_x, .y = highest_y },
                               .end = (Position){ .x = max_x, .y = highest_y } };
    }

    LOG_CRITICAL("Exit slot is not vertical");
}
