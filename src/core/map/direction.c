#include "direction.h"
#include <assert.h>

CardinalDirection opposite_cardinal_direction(CardinalDirection direction) {
    switch (direction) {
        case CARDINAL_DIRECTION_NORTH:
            return CARDINAL_DIRECTION_SOUTH;
        case CARDINAL_DIRECTION_SOUTH:
            return CARDINAL_DIRECTION_NORTH;
        case CARDINAL_DIRECTION_EAST:
            return CARDINAL_DIRECTION_WEST;
        case CARDINAL_DIRECTION_WEST:
            return CARDINAL_DIRECTION_EAST;
        default:
            assert(false);
    }
}
