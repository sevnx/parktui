#pragma once
#include "core/map/map.h"
#include "core/map/slot.h"

typedef struct Parking {
    Map map;

    ParkingSlot* parking_slots;
    uint8_t number_of_parking_slot;
    uint8_t number_of_parking_slot_occupied;

    EntryExitSlot* entries;
    uint8_t number_of_entry;

    EntryExitSlot* exits;
    uint8_t number_of_exit;
} Parking;

void init_parking(Arena* arena, Parking* parking, const char* file_path);
