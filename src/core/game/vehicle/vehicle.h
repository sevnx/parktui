#pragma once

#include "core/map/direction.h"
#include "core/map/map.h"
#include "core/map/slot.h"
#include "lib/alloc/arena.h"
#include "lib/coords/position.h"
#include "lib/coords/size.h"
#include "lib/ui/terminal.h"
#include <stdbool.h>
#include <wchar.h>

typedef enum {
    VEHICLE_COLOR_RED = TERM_COLOR_RED,
    VEHICLE_COLOR_GREEN = TERM_COLOR_GREEN,
    VEHICLE_COLOR_BLUE = TERM_COLOR_BLUE,
    VEHICLE_COLOR_YELLOW = TERM_COLOR_YELLOW,
    VEHICLE_COLOR_CYAN = TERM_COLOR_CYAN,
    VEHICLE_COLOR_MAGENTA = TERM_COLOR_MAGENTA,
    VEHICLE_COLOR_WHITE = TERM_COLOR_WHITE,
} VehicleColor;

#define VEHICLE_COLOR_COUNT 7

typedef enum {
    VEHICLE_TYPE_CAR = 0,
} VehicleType;

typedef enum {
    VEHICLE_STATE_ENTERING,
    VEHICLE_STATE_SEARCHING,
    VEHICLE_STATE_PARKED,
    VEHICLE_STATE_LEAVING,
    VEHICLE_STATE_EXITING,
    VEHICLE_STATE_EXITED
} VehicleStateKind;

typedef enum {
    VEHICLE_MOVEMENT_RESULT_SUCCESS,
    VEHICLE_MOVEMENT_RESULT_BLOCKED,
    VEHICLE_MOVEMENT_RESULT_INVALID_POSITION,
    VEHICLE_MOVEMENT_RESULT_CANNOT_MOVE,
} VehicleMovementResult;

typedef struct VehicleStateData {
    struct {
        EntryExitSlot* entry;
    } entering;
    struct {
        ParkingSlot* parking_slot;
        // TODO: Add move positions
    } searching;
    struct {
        ParkingSlot* parking_slot;
    } parked;
    struct {
        char unused;
        // TODO: Add move positions
    } leaving;
    struct {
        EntryExitSlot* exit;
    } exiting;
} VehicleStateData;

typedef struct VehicleState {
    VehicleStateKind kind;
    VehicleStateData data;
} VehicleState;

#define VEHICLE_TYPE_COUNT 1

/** Size of the vehicle based on direction it is facing, needed to properly display it in the
 * terminal */
typedef struct {
    Size horizontal_size;
    Size vertical_size;
} VehicleSize;

extern const VehicleSize VEHICLE_TYPE_SIZE[VEHICLE_TYPE_COUNT];

typedef struct {
    /** Vehicle type, which determines the size of the vehicle */
    VehicleType type;
    /** String representation of the vehicle on the map */
    wchar_t** representations[CARDINAL_DIRECTION_COUNT];
} VehicleModel;

typedef enum {
    TURN_LEFT,
    TURN_RIGHT,
} TurnDirection;

#define OPPOSITE_TURN_DIRECTION(direction) ((direction == TURN_LEFT) ? TURN_RIGHT : TURN_LEFT)

#define TURN_DIRECTION_COUNT 2

typedef enum {
    MOVEMENT_FORWARD,
    MOVEMENT_REVERSE,
} MovementDirection;

#define MOVEMENT_DIRECTION_COUNT 2

int vehicle_model_load(VehicleModel* model, Arena* arena, VehicleType type, const char* file_path);

typedef struct Vehicle {
    PositionLine front;
    CardinalDirection facing;
    int8_t speed;
    VehicleType type;
    VehicleModel* model;
    VehicleColor color;
    VehicleState state;
    MovementDirection movement_dir;
    struct Vehicle* next;
} Vehicle;

Size vehicle_get_size(const Vehicle* vehicle);

PositionLine vehicle_get_rear_line(CardinalDirection facing, Size vehicle_size, PositionLine front);

VehicleMovementResult move_check(Size vehicle_size,
                                 PositionLine old_front,
                                 PositionLine new_front,
                                 CardinalDirection facing,
                                 Map* map,
                                 Arena* arena);

VehicleMovementResult vehicle_advance_check(const Vehicle* vehicle,
                                            Map* map,
                                            MovementDirection movement_dir);

void vehicle_advance(Vehicle* vehicle, Map* map, MovementDirection movement_dir);

VehicleMovementResult vehicle_turn_check(const Vehicle* vehicle, Map* map, TurnDirection direction);

void vehicle_turn(Vehicle* vehicle, Map* map, TurnDirection direction);

void vehicle_set_road_occupancy(const Vehicle* vehicle, Map* map, bool occupied);
