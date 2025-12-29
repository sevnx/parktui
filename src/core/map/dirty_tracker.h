#pragma once

#include "core/map/map.h"
#include "core/map/slot.h"
#include "lib/alloc/arena.h"
#include "lib/collection/dynamic_array.h"
#include "lib/coords/position.h"

typedef struct ParkingSlot* ParkingSlotPtr;
typedef struct EntryExitSlot* EntryExitSlotPtr;

DYNAMIC_ARRAY_DEFINE(ParkingSlotPtr);
DYNAMIC_ARRAY_DEFINE(EntryExitSlotPtr);

typedef struct DirtyTracker {
    Arena* arena;
    PositionArray dirty_cells;
    ParkingSlotPtrArray dirty_parking_slots;
    EntryExitSlotPtrArray dirty_entry_exit_slots;
} DirtyTracker;

void dirty_tracker_init(DirtyTracker* tracker, Arena* arena);

void dirty_tracker_mark_cell(DirtyTracker* tracker, Position position);

void dirty_tracker_mark_parking_slot(DirtyTracker* tracker, ParkingSlot* slot);

void dirty_tracker_mark_entry_exit_slot(DirtyTracker* tracker, EntryExitSlot* slot);

void dirty_tracker_clear(DirtyTracker* tracker);
