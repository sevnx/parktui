#pragma once
#include "../../ui/position.h"
#include <stdbool.h>

typedef struct ParkingSlot {
    bool occupied;
    Position* positions;
    int positionCount;
} Slot;
