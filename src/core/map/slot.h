#pragma once
#include "lib/coords/position.h"

typedef struct Slot {
    bool occupied;
    Position* positions;
    uint8_t positionCount;
} Slot;

typedef struct ParkingSlot {
    Slot slot;
    Position* indicatorPositions;
    uint8_t indicatorPositionCount;
} ParkingSlot;

typedef struct EntryExitSlot {
    Slot slot;
    Position* barrierPositions;
    uint8_t barrierPositionCount;
} EntryExitSlot;
