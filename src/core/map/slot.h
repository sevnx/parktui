#pragma once

#include "lib/coords/position.h"
#include <stdbool.h>

typedef struct Slot {
    bool occupied;
    Position* positions;
    uint8_t position_count;
} Slot;

typedef struct ParkingSlot {
    Slot slot;
    Position* indicator_positions;
    uint8_t indicator_position_count;
} ParkingSlot;

typedef struct EntryExitSlot {
    Slot slot;
    Position* barrier_positions;
    uint8_t barrier_position_count;
} EntryExitSlot;
