#pragma once
#include "shared/position.h"

typedef struct Slot {
    bool occupied;
    Position* positions;
    int positionCount;
} Slot;

typedef struct ParkingSlot {
    Slot* slot;
    Position* indicatorPositions;
    uint8_t indicatorPositionCount;
} ParkingSlot;

typedef struct EntrySlot {
    Slot* slot;
    Position* barrierPositions;
    uint8_t barrierPositionCount;
} EntryExitSlot;
