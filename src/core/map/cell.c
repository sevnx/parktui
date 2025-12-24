#include "cell.h"
#include "core/map/direction.h"
#include <assert.h>

bool can_move_from_cardinal_to_direction(CardinalDirection direction_from, Direction direction_to) {
    switch (direction_to) {
        case SOUTH:
            return direction_from != CARDINAL_DIRECTION_NORTH;
        case NORTH:
            return direction_from != CARDINAL_DIRECTION_SOUTH;
        case WEST:
            return direction_from != CARDINAL_DIRECTION_EAST;
        case EAST:
            return direction_from != CARDINAL_DIRECTION_WEST;
        case SOUTH_WEST:
            return direction_from != CARDINAL_DIRECTION_NORTH &&
                   direction_from != CARDINAL_DIRECTION_EAST;
        case NORTH_WEST:
            return direction_from != CARDINAL_DIRECTION_SOUTH &&
                   direction_from != CARDINAL_DIRECTION_EAST;
        case SOUTH_EAST:
            return direction_from != CARDINAL_DIRECTION_NORTH &&
                   direction_from != CARDINAL_DIRECTION_WEST;
        case NORTH_EAST:
            return direction_from != CARDINAL_DIRECTION_SOUTH &&
                   direction_from != CARDINAL_DIRECTION_WEST;
        default:
            return false;
    }
}

/** Checks if we can move into a specific cell (i.e. if the cell is traversable and not occupied) */
bool cell_can_move_into(Cell* cell, int16_t vehicle_id) {
    int16_t occupied_by_target;

    switch (cell->type) {
        case ROAD:
            occupied_by_target = cell->data.road.occupied_by;
            break;
        case ENTRY:
            occupied_by_target = cell->data.entry.entry->slot.occupied_by;
            break;
        case EXIT:
            occupied_by_target = cell->data.exit.exit->slot.occupied_by;
            break;
        case BARRIER:
            if (cell->data.barrier.barrier->barrier_state != BARRIER_STATE_OPEN) {
                return false;
            }
            occupied_by_target = cell->data.barrier.barrier->slot.occupied_by;
            break;
        case PARKING_SLOT:
            occupied_by_target = cell->data.parking_slot.parking_slot->slot.occupied_by;
            break;
        case WALL:
        case PARKING_SLOT_INDICATOR:
        case TICKET_MACHINE:
        case DECORATION:
            return false;
        default:
            assert(false);
            break;
    }

    return occupied_by_target == vehicle_id || occupied_by_target == SLOT_UNOCCUPIED;
}

bool cell_type_can_move_from_to(CellType from, CellType to) {
    if (from == to) {
        return true;
    }

    switch (from) {
        case ROAD:
            return to == PARKING_SLOT || to == EXIT;
        // After an entry / exit, there is always a barrier
        case ENTRY:
        case EXIT:
            return to == BARRIER;
        // After the entry / exit barrier / parking slot, there is always a road
        case BARRIER:
        case PARKING_SLOT:
            return to == ROAD;
        // Invalid sources
        case PARKING_SLOT_INDICATOR:
        case TICKET_MACHINE:
        case WALL:
        case DECORATION:
        default:
            assert(false);
            return false;
    }
}

bool can_move_between_roads(Direction road_from, Direction road_to) {
    switch (road_from) {
        case NORTH:
            return road_to != SOUTH;
        case SOUTH:
            return road_to != NORTH;
        case EAST:
            return road_to != WEST;
        case WEST:
            return road_to != EAST;
        case NORTH_EAST:
            return can_move_from_cardinal_to_direction(CARDINAL_DIRECTION_NORTH, road_to) ||
                   can_move_from_cardinal_to_direction(CARDINAL_DIRECTION_EAST, road_to);
        case NORTH_WEST:
            return can_move_from_cardinal_to_direction(CARDINAL_DIRECTION_NORTH, road_to) ||
                   can_move_from_cardinal_to_direction(CARDINAL_DIRECTION_WEST, road_to);
        case SOUTH_EAST:
            return can_move_from_cardinal_to_direction(CARDINAL_DIRECTION_SOUTH, road_to) ||
                   can_move_from_cardinal_to_direction(CARDINAL_DIRECTION_EAST, road_to);
        case SOUTH_WEST:
            return can_move_from_cardinal_to_direction(CARDINAL_DIRECTION_SOUTH, road_to) ||
                   can_move_from_cardinal_to_direction(CARDINAL_DIRECTION_WEST, road_to);
        default:
            return false;
    }
}

bool cell_equals(Cell* cell1, Cell* cell2) {
    if (cell1->type != cell2->type) {
        return false;
    }

    switch (cell1->type) {
        case ROAD:
            return cell1->data.road.direction == cell2->data.road.direction;
        case ENTRY:
            return cell1->data.entry.entry == cell2->data.entry.entry;
        case EXIT:
            return cell1->data.exit.exit == cell2->data.exit.exit;
        case BARRIER:
            return cell1->data.barrier.barrier == cell2->data.barrier.barrier;
        case PARKING_SLOT:
            return cell1->data.parking_slot.parking_slot == cell2->data.parking_slot.parking_slot;
        case PARKING_SLOT_INDICATOR:
            return cell1->data.indicator.indicator == cell2->data.indicator.indicator;
        case DECORATION:
            return cell1->data.decoration.decoration == cell2->data.decoration.decoration;
        case TICKET_MACHINE:
            return true;
        case WALL:
            return true;
        default:
            assert(false);
            return false;
    }
}
