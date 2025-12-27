#pragma once

#include "core/map/direction.h"
#include "lib/coords/position.h"
#include <stdbool.h>

#define SLOT_UNOCCUPIED -1

typedef struct Slot {
    int16_t occupied_by;
    Position* positions;
    uint8_t position_count;
} Slot;

typedef struct ParkingSlot {
    Slot slot;
    CardinalDirection orientation;
    Position* indicator_positions;
    uint8_t indicator_position_count;
} ParkingSlot;

typedef enum BarrierState {
    BARRIER_STATE_CLOSED,
    BARRIER_STATE_OPEN,
} BarrierState;

typedef struct EntryExitSlot {
    Slot slot;
    CardinalDirection orientation;
    Position* barrier_positions;
    uint8_t barrier_position_count;
    BarrierState barrier_state;
} EntryExitSlot;

PositionLine parking_get_parking_slot_front(ParkingSlot* slot);

PositionLine parking_get_parking_slot_enter_line(ParkingSlot* slot);

PositionLine parking_get_exit_slot_enter_line(EntryExitSlot* slot);

PositionLine parking_get_entry_slot_front(EntryExitSlot* slot);

PositionLine parking_get_exit_slot_front(EntryExitSlot* slot);
