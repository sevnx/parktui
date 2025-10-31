#pragma once
#include "core/map/map.h"
#include "core/map/slot.h"

typedef struct Parking {
    Map map;

    Slot* parkingSlot;
    uint8_t numberOfParkingSlot;

    Slot* entry;
    uint8_t numberOfEntry;

    Slot* exit;
    uint8_t numberOfExit;
} Parking;

void init_parking(Parking* parking, const char* filePath, Arena* arena);
