#pragma once
#include "core/map/map.h"
#include "core/map/slot.h"

typedef struct Parking {
    Map map;

    ParkingSlot* parkingSlot;
    uint8_t numberOfParkingSlot;

    EntryExitSlot* entry;
    uint8_t numberOfEntry;

    EntryExitSlot* exit;
    uint8_t numberOfExit;
} Parking;

void init_parking(Parking* parking, const char* filePath, Arena* arena);
