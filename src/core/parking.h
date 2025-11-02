#pragma once
#include "core/map/map.h"
#include "core/map/slot.h"

typedef struct Parking {
    Map map;

    ParkingSlot* parkingSlot;
    uint8_t numberOfParkingSlot;
    uint8_t numberOfParkingSlotOccupied;

    EntryExitSlot* entry;
    uint8_t numberOfEntry;

    EntryExitSlot* exit;
    uint8_t numberOfExit;
} Parking;

void init_parking(Arena* arena, Parking* parking, const char* filePath);
