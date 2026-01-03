#pragma once

#include "core/game/parking.h"
#include "core/game/session_time.h"
#include "core/map/direction.h"
#include "core/map/map.h"
#include "core/map/slot.h"
#include "lib/alloc/arena.h"
#include "lib/collection/dynamic_array.h"
#include "lib/coords/position.h"
#include "lib/coords/size.h"
#include "lib/ui/terminal.h"
#include <stdbool.h>
#include <wchar.h>

DYNAMIC_ARRAY_DEFINE(PositionLine);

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
} VehicleMovementResultKind;

typedef union VehicleMovementResultData {
    struct {
        PositionLine new_front;
        CardinalDirection new_facing;
        CellType new_front_cell_type;
    } success;
    struct {
        int16_t blocked_by;
    } blocked;
    struct {
        char unused;
    } invalid_position;
    struct {
        char unused;
    } cannot_move;
} VehicleMovementResultData;

typedef struct VehicleMovementResult {
    VehicleMovementResultKind kind;
    VehicleMovementResultData data;
} VehicleMovementResult;

typedef enum {
    VEHICLE_PARKED_IDLING,
    VEHICLE_PARKED_REVERSING,
    VEHICLE_PARKED_TURNING_INTO_ROAD,
    VEHICLE_PARKED_GOING_BACK_IN,
    VEHICLE_PARKED_AFTER_GOING_BACK_IN,
} VehicleParkedStatus;

typedef enum {
    STEER_LEFT,
    STEER_RIGHT,
    STEER_STRAIGHT,
} SteeringDirection;

#define STEER_DIRECTION_COUNT 3

typedef enum {
    DRIVE_FORWARD,
    DRIVE_REVERSE,
} DriveDirection;

typedef struct {
    DriveDirection drive_dir;
    SteeringDirection steer_dir;
} Move;

typedef union VehicleStateData {
    struct {
        EntryExitSlot* entry;
        uint8_t frames_to_open_barrier;
    } entering;
    struct {
        // Is in parking slot
        bool in_parking_slot;
        // List of position lines that we made decisions
        PositionLineArray random_turned_lines;

        // These attributes are set once we are in the parking slot
        ParkingSlot* parking_slot;
        SteeringDirection steer_into_slot;
    } searching;
    struct {
        ParkingSlot* parking_slot;
        VehicleParkedStatus parked_status;
        SteeringDirection steer_out_of_slot;
    } parked;
    struct {
        EntryExitSlot* moving_to_exit;
        PositionLine exit_line;
        bool exit_line_same_line;
        PositionLineArray random_turned_lines;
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

typedef enum {
    // Short stays
    VEHICLE_PROFILE_SHORT_STAY,
    // Longer stays
    VEHICLE_PROFILE_MEDIUM_STAY,
    // Longest stays
    VEHICLE_PROFILE_LONG_STAY,
    // Abandons the car on the parking lot
    VEHICLE_PROFILE_ABANDONED,
} VehicleProfile;

#define VEHICLE_PROFILE_COUNT 4

typedef struct Vehicle {
    SessionTime since_spawn;
    int16_t id;
    PositionLine front;
    CardinalDirection facing;
    int8_t speed;
    VehicleModel* model;
    VehicleColor color;
    VehicleState state;
    VehicleProfile profile;
    struct Vehicle* next;
} Vehicle;

Size vehicle_get_size(const CardinalDirection facing);

PositionLine vehicle_get_rear_line(CardinalDirection facing, PositionLine front);

VehicleMovementResult vehicle_check_move(const Vehicle* vehicle, const Map* map, Move move);

void vehicle_move(Vehicle* vehicle, Parking* parking, Move move);

void vehicle_set_road_occupancy(const Vehicle* vehicle, Arena* arena, Map* map, bool occupied);

bool vehicle_is_in_position_line(const Vehicle* vehicle, PositionLine line, Map* map, Arena* arena);
