#include "slot.h"
#include "core/game/vehicle/vehicle.h"
#include "core/map/direction.h"
#include "lib/error/exit.h"
#include <stdint.h>

static void get_position_x_bounds(Position* positions,
                                  uint16_t position_count,
                                  uint16_t* min_x,
                                  uint16_t* max_x) {
    *min_x = UINT16_MAX;
    *max_x = 0;
    for (int index = 0; index < position_count; index++) {
        Position pos = positions[index];
        if (pos.x < *min_x) {
            *min_x = pos.x;
        }
        if (pos.x > *max_x) {
            *max_x = pos.x;
        }
    }
}

static void get_position_y_bounds(Position* positions,
                                  uint16_t position_count,
                                  uint16_t* min_y,
                                  uint16_t* max_y) {
    *min_y = UINT16_MAX;
    *max_y = 0;
    for (int index = 0; index < position_count; index++) {
        Position pos = positions[index];
        if (pos.y < *min_y) {
            *min_y = pos.y;
        }
        if (pos.y > *max_y) {
            *max_y = pos.y;
        }
    }
}

static PositionLine get_slot_front(Slot* slot,
                                   Position* adjacent_separators,
                                   CardinalDirection orientation) {
    switch (orientation) {
        case CARDINAL_DIRECTION_NORTH: {
            uint16_t min_y, max_y;
            get_position_y_bounds(slot->positions, slot->position_count, &min_y, &max_y);
            return (
              PositionLine){ .start = (Position){ .x = adjacent_separators[0].x + 1, .y = min_y },
                             .end = (Position){ .x = adjacent_separators[0].x + 1, .y = max_y } };
        }
        case CARDINAL_DIRECTION_SOUTH: {
            uint16_t min_y, max_y;
            get_position_y_bounds(slot->positions, slot->position_count, &min_y, &max_y);
            return (
              PositionLine){ .start = (Position){ .x = adjacent_separators[0].x - 1, .y = max_y },
                             .end = (Position){ .x = adjacent_separators[0].x - 1, .y = min_y } };
        }
        case CARDINAL_DIRECTION_EAST: {
            uint16_t min_x, max_x;
            get_position_x_bounds(slot->positions, slot->position_count, &min_x, &max_x);
            return (
              PositionLine){ .start = (Position){ .x = min_x, .y = adjacent_separators[0].y - 1 },
                             .end = (Position){ .x = max_x, .y = adjacent_separators[0].y - 1 } };
        }
        case CARDINAL_DIRECTION_WEST: {
            uint16_t min_x, max_x;
            get_position_x_bounds(slot->positions, slot->position_count, &min_x, &max_x);
            return (
              PositionLine){ .start = (Position){ .x = max_x, .y = adjacent_separators[0].y + 1 },
                             .end = (Position){ .x = min_x, .y = adjacent_separators[0].y + 1 } };
        }
        default:
            EXIT_WITH_MESSAGE("Invalid orientation");
    }
}

PositionLine parking_get_parking_slot_front(ParkingSlot* slot) {
    return get_slot_front(&slot->slot, slot->indicator_positions, slot->orientation);
}

PositionLine parking_get_parking_slot_enter_line(ParkingSlot* slot) {
    PositionLine enter_line = parking_get_parking_slot_front(slot);
    VehicleSize vehicle_size = VEHICLE_SIZE;

    switch (slot->orientation) {
        case CARDINAL_DIRECTION_NORTH:
            enter_line.start.x =
              (uint16_t)(enter_line.start.x + vehicle_size.vertical_size.height - 1);
            enter_line.end.x = (uint16_t)(enter_line.end.x + vehicle_size.vertical_size.height - 1);
            break;
        case CARDINAL_DIRECTION_SOUTH:
            enter_line.start.x =
              (uint16_t)(enter_line.start.x - vehicle_size.vertical_size.height + 1);
            enter_line.end.x = (uint16_t)(enter_line.end.x - vehicle_size.vertical_size.height + 1);
            break;
        case CARDINAL_DIRECTION_EAST:
            enter_line.start.y =
              (uint16_t)(enter_line.start.y - vehicle_size.horizontal_size.width + 1);
            enter_line.end.y =
              (uint16_t)(enter_line.end.y - vehicle_size.horizontal_size.width + 1);
            break;
        case CARDINAL_DIRECTION_WEST:
            enter_line.start.y =
              (uint16_t)(enter_line.start.y + vehicle_size.horizontal_size.width - 1);
            enter_line.end.y =
              (uint16_t)(enter_line.end.y + vehicle_size.horizontal_size.width - 1);
            break;
        default:
            EXIT_WITH_MESSAGE("Invalid orientation");
    }

    return enter_line;
}

PositionLine parking_get_exit_slot_enter_line(EntryExitSlot* slot) {
    PositionLine enter_line = parking_get_exit_slot_front(slot);
    VehicleSize vehicle_size = VEHICLE_SIZE;

    switch (slot->orientation) {
        case CARDINAL_DIRECTION_NORTH:
            enter_line.start.x += vehicle_size.vertical_size.height;
            enter_line.end.x += vehicle_size.vertical_size.height;
            break;
        case CARDINAL_DIRECTION_SOUTH:
            enter_line.start.x -= vehicle_size.vertical_size.height;
            enter_line.end.x -= vehicle_size.vertical_size.height;
            break;
        case CARDINAL_DIRECTION_EAST:
            enter_line.start.y -= vehicle_size.horizontal_size.width;
            enter_line.end.y -= vehicle_size.horizontal_size.width;
            break;
        case CARDINAL_DIRECTION_WEST:
            enter_line.start.y += vehicle_size.horizontal_size.width;
            enter_line.end.y += vehicle_size.horizontal_size.width;
            break;
        default:
            EXIT_WITH_MESSAGE("Invalid orientation");
    }

    return enter_line;
}

PositionLine parking_get_entry_slot_front(EntryExitSlot* slot) {
    return get_slot_front(&slot->slot, slot->barrier_positions, slot->orientation);
}

PositionLine parking_get_exit_slot_front(EntryExitSlot* slot) {
    return get_slot_front(&slot->slot, slot->barrier_positions, slot->orientation);
}
