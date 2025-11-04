#pragma once
#include "core/map/map.h"
#include "core/map/slot.h"

typedef struct Parking {
    Map map;

    ParkingSlot* parkingSlots;
    uint8_t numberOfParkingSlot;
    uint8_t numberOfParkingSlotOccupied;

    EntryExitSlot* entries;
    uint8_t numberOfEntry;

    EntryExitSlot* exits;
    uint8_t numberOfExit;
} Parking;

void init_parking(Arena* arena, Parking* parking, const char* filePath);
