#pragma once

#include "lib/coords/position.h"
#include <stdbool.h>

#define SLOT_UNOCCUPIED -1

typedef struct Slot {
    int16_t occupied_by;
    Position* positions;
    uint8_t position_count;
} Slot;

typedef enum {
    SLOT_ORIENTATION_EAST,
    SLOT_ORIENTATION_WEST,
} SlotOrientation;

typedef struct ParkingSlot {
    Slot slot;
    SlotOrientation orientation;
    Position* indicator_positions;
    uint8_t indicator_position_count;
} ParkingSlot;

typedef struct EntryExitSlot {
    Slot slot;
    SlotOrientation orientation;
    Position* barrier_positions;
    uint8_t barrier_position_count;
} EntryExitSlot;

PositionLine parking_get_parking_slot_front(ParkingSlot* slot);

PositionLine parking_get_entry_slot_front(EntryExitSlot* slot);

PositionLine parking_get_exit_slot_front(EntryExitSlot* slot);
