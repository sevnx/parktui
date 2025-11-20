#include "cell.h"
#include "core/map/direction.h"
#include <assert.h>

bool can_move_from_cardinal_to_cardinal(CardinalDirection direction_from,
                                        CardinalDirection direction_to) {
    switch (direction_from) {
        case CARDINAL_DIRECTION_NORTH:
            return direction_to != CARDINAL_DIRECTION_SOUTH;
        case CARDINAL_DIRECTION_SOUTH:
            return direction_to != CARDINAL_DIRECTION_NORTH;
        case CARDINAL_DIRECTION_EAST:
            return direction_to != CARDINAL_DIRECTION_WEST;
        case CARDINAL_DIRECTION_WEST:
            return direction_to != CARDINAL_DIRECTION_EAST;
    }
}

bool can_move_from_cardinal_to_direction(CardinalDirection direction_from, Direction direction_to) {
    switch (direction_to) {
        case SOUTH:
            return can_move_from_cardinal_to_cardinal(direction_from, CARDINAL_DIRECTION_SOUTH);
        case NORTH:
            return can_move_from_cardinal_to_cardinal(direction_from, CARDINAL_DIRECTION_NORTH);
        case WEST:
            return can_move_from_cardinal_to_cardinal(direction_from, CARDINAL_DIRECTION_WEST);
        case EAST:
            return can_move_from_cardinal_to_cardinal(direction_from, CARDINAL_DIRECTION_EAST);
        case SOUTH_WEST:
            return can_move_from_cardinal_to_cardinal(direction_from, CARDINAL_DIRECTION_SOUTH) &&
                   can_move_from_cardinal_to_cardinal(direction_from, CARDINAL_DIRECTION_WEST);
        case NORTH_WEST:
            return can_move_from_cardinal_to_cardinal(direction_from, CARDINAL_DIRECTION_NORTH) &&
                   can_move_from_cardinal_to_cardinal(direction_from, CARDINAL_DIRECTION_WEST);
        case SOUTH_EAST:
            return can_move_from_cardinal_to_cardinal(direction_from, CARDINAL_DIRECTION_SOUTH) &&
                   can_move_from_cardinal_to_cardinal(direction_from, CARDINAL_DIRECTION_EAST);
        case NORTH_EAST:
            return can_move_from_cardinal_to_cardinal(direction_from, CARDINAL_DIRECTION_NORTH) &&
                   can_move_from_cardinal_to_cardinal(direction_from, CARDINAL_DIRECTION_EAST);
        default:
            return false;
    }
}

bool cell_can_move_from_to(Cell* from, Cell* to) {
    switch (from->type) {
        case ROAD:
            // Take into account the direction of the road
            if (to->type == ROAD) {
                if (to->data.road.occupied) {
                    return false;
                }

                Direction direction_from = from->data.road.direction;
                Direction direction_to = to->data.road.direction;
                switch (direction_from) {
                    case NORTH:
                        return direction_to != SOUTH;
                    case SOUTH:
                        return direction_to != NORTH;
                    case EAST:
                        return direction_to != WEST;
                    case WEST:
                        return direction_to != EAST;
                    case NORTH_EAST:
                        return can_move_from_cardinal_to_direction(CARDINAL_DIRECTION_NORTH,
                                                                   direction_to) ||
                               can_move_from_cardinal_to_direction(CARDINAL_DIRECTION_EAST,
                                                                   direction_to);
                    case NORTH_WEST:
                        return can_move_from_cardinal_to_direction(CARDINAL_DIRECTION_NORTH,
                                                                   direction_to) ||
                               can_move_from_cardinal_to_direction(CARDINAL_DIRECTION_WEST,
                                                                   direction_to);
                    case SOUTH_EAST:
                        return can_move_from_cardinal_to_direction(CARDINAL_DIRECTION_SOUTH,
                                                                   direction_to) ||
                               can_move_from_cardinal_to_direction(CARDINAL_DIRECTION_EAST,
                                                                   direction_to);
                    case SOUTH_WEST:
                        return can_move_from_cardinal_to_direction(CARDINAL_DIRECTION_SOUTH,
                                                                   direction_to) ||
                               can_move_from_cardinal_to_direction(CARDINAL_DIRECTION_WEST,
                                                                   direction_to);
                    default:
                        return false;
                }
            }

            if (to->type == EXIT) {
                return !to->data.exit.exit->slot.occupied;
            }

            if (to->type == PARKING_SLOT) {
                return !to->data.parking_slot.parking_slot->slot.occupied;
            }

            return false;
        case ENTRY:
        case EXIT:
            // After an entry / exit, there is always a barrier
            return to->type == BARRIER || from->type == to->type;
        case BARRIER:
        case PARKING_SLOT:
            // After the entry / exit barrier / parking slot, there is always a road
            return to->type == ROAD || from->type == to->type;
        // Invalid sources
        case TICKET_MACHINE:
        case PARKING_SLOT_INDICATOR:
        case WALL:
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
        case TICKET_MACHINE:
            return true;
        case WALL:
            return true;
        default:
            assert(false);
            return false;
    }
}

bool is_cell_type_traversable(CellType type) {
    switch (type) {
        case ROAD:
        case ENTRY:
        case EXIT:
        case BARRIER:
        case PARKING_SLOT:
            return true;
        case PARKING_SLOT_INDICATOR:
        case TICKET_MACHINE:
        case WALL:
            return false;
        default:
            assert(false);
    }
}
