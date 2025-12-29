#include "dirty_tracker.h"

// None of the functions check if the item is already in the array, because it's not worth the
// performance cost especially since the array isn't expected to be large

void dirty_tracker_init(DirtyTracker* tracker, Arena* arena) {
    tracker->arena = arena;
    DYNAMIC_ARRAY_INIT(tracker->dirty_cells);
    DYNAMIC_ARRAY_INIT(tracker->dirty_parking_slots);
    DYNAMIC_ARRAY_INIT(tracker->dirty_entry_exit_slots);
}

void dirty_tracker_mark_cell(DirtyTracker* tracker, Position position) {
    DYNAMIC_ARRAY_PUSH(tracker->arena, tracker->dirty_cells, position);
}

void dirty_tracker_mark_parking_slot(DirtyTracker* tracker, ParkingSlot* slot) {
    DYNAMIC_ARRAY_PUSH(tracker->arena, tracker->dirty_parking_slots, slot);
}

void dirty_tracker_mark_entry_exit_slot(DirtyTracker* tracker, EntryExitSlot* slot) {
    DYNAMIC_ARRAY_PUSH(tracker->arena, tracker->dirty_entry_exit_slots, slot);
}

void dirty_tracker_clear(DirtyTracker* tracker) {
    DYNAMIC_ARRAY_CLEAR(tracker->dirty_cells);
    DYNAMIC_ARRAY_CLEAR(tracker->dirty_parking_slots);
    DYNAMIC_ARRAY_CLEAR(tracker->dirty_entry_exit_slots);
}
