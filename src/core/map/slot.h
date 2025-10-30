#pragma once
#include "../../shared/position.h"

typedef struct Slot {
    bool occupied;
    Position* positions;
    int positionCount;
} Slot;
