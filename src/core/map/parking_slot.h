#pragma once
#include "../../ui/position.h"
#include <stdbool.h>

typedef struct ParkingSlot {
    short id;
    bool occupied;
    Position* position;
    int positionCount;
} ParkingSlot;
