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

typedef enum {
    TURN_LEFT,
    TURN_RIGHT,
} TurnDirection;

typedef enum {
    MOVEMENT_FORWARD,
    MOVEMENT_REVERSE,
} MovementDirection;

typedef union VehicleStateData {
    struct {
        EntryExitSlot* entry;
        uint8_t frames_to_open_barrier;
    } entering;
    struct {
        ParkingSlot* parking_slot;
        // The line from where the vehicle can enter the parking slot
        PositionLine parking_slot_enter_line;
        TurnDirection parking_slot_enter_turn_direction;
        bool parking_slot_enter_line_reached;
    } searching;
    struct {
        ParkingSlot* parking_slot;
        bool leaving_parking_slot;
    } parked;
    struct {
        EntryExitSlot* moving_to_exit;
        PositionLine exit_line;
    } leaving;
    struct {
        EntryExitSlot* exit;
        bool is_in_front_of_barrier;
        uint8_t frames_to_open_barrier;
    } exiting;
    struct {
        char unused;
    } exited;
} VehicleStateData;

typedef struct VehicleState {
    VehicleStateKind kind;
    VehicleStateData data;
} VehicleState;

/** Size of the vehicle based on direction it is facing, needed to properly display it in the
 * terminal */
typedef struct {
    Size horizontal_size;
    Size vertical_size;
} VehicleSize;

extern const VehicleSize VEHICLE_SIZE;

typedef struct {
    /** String representation of the vehicle on the map */
    wchar_t** representations[CARDINAL_DIRECTION_COUNT];
} VehicleModel;

/** Loads a vehicle model from a file
 * Returns 0 on success, -1 on failure
 */
int vehicle_model_load(VehicleModel* model, Arena* arena, const char* file_path);

typedef struct Vehicle {
    uint32_t spawn_time;
    int16_t id;
    PositionLine front;
    CardinalDirection facing;
    int8_t speed;
    VehicleModel* model;
    VehicleColor color;
    VehicleState state;
    MovementDirection movement_dir;
    struct Vehicle* next;
} Vehicle;

Size vehicle_get_size(const CardinalDirection facing);

PositionLine vehicle_get_rear_line(CardinalDirection facing, PositionLine front);

VehicleMovementResult vehicle_advance_check(const Vehicle* vehicle,
                                            Map* map,
                                            MovementDirection movement_dir);

void vehicle_advance(Vehicle* vehicle, Map* map, MovementDirection movement_dir);

VehicleMovementResult vehicle_turn_check(const Vehicle* vehicle, Map* map, TurnDirection direction);

void vehicle_turn(Vehicle* vehicle, Map* map, TurnDirection direction);

void vehicle_set_road_occupancy(const Vehicle* vehicle, Arena* arena, Map* map, bool occupied);

bool vehicle_is_in_position_line(const Vehicle* vehicle, PositionLine line, Map* map, Arena* arena);
