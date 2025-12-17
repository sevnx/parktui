#pragma once

typedef enum {
    CARDINAL_DIRECTION_NORTH,
    CARDINAL_DIRECTION_SOUTH,
    CARDINAL_DIRECTION_EAST,
    CARDINAL_DIRECTION_WEST,
} CardinalDirection;

#define CARDINAL_DIRECTION_COUNT 4

typedef enum {
    NORTH,
    SOUTH,
    EAST,
    WEST,
    NORTH_EAST,
    NORTH_WEST,
    SOUTH_EAST,
    SOUTH_WEST,
} Direction;

CardinalDirection opposite_cardinal_direction(CardinalDirection direction);
