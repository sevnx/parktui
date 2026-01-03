#pragma once
#include "core/map/dirty_tracker.h"
#include "core/map/map.h"
#include "core/map/slot.h"

typedef struct Parking {
    Map* map;

    ParkingSlot* parking_slots;
    uint8_t parking_slot_count;
    uint8_t parked_vehicle_count;

    EntryExitSlot* entries;
    uint8_t entry_count;

    EntryExitSlot* exits;
    uint8_t exit_count;

    DirtyTracker dirty_tracker;
} Parking;

void parking_init(Arena* arena, Parking* parking, Map* map);
