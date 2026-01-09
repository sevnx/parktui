#include "vehicle.h"
#include "core/game/parking.h"
#include "core/map/cell.h"
#include "core/map/direction.h"
#include "core/map/dirty_tracker.h"
#include "core/map/map.h"
#include "core/utils/scratch_arena.h"
#include "lib/collection/dynamic_array.h"
#include "lib/coords/position.h"
#include "lib/error/exit.h"
#include "lib/logger/logger.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>

#define LINE_BUFFER_SIZE 32

const VehicleSize VEHICLE_SIZE = { .horizontal_size = { .width = 5, .height = 3 },
                                   .vertical_size = { .width = 4, .height = 4 } };

static PositionLine move_line(PositionLine line, int16_t dx, int16_t dy);
static void dir_to_delta(CardinalDirection dir, int16_t* dx, int16_t* dy);
static bool are_cells_in_position_line_same(PositionLine line, const Map* map, Arena* arena);

static void get_vehicle_bounds(const CardinalDirection facing,
                               const PositionLine* front,
                               const PositionLine* rear,
                               Position* min,
                               Position* max);

static VehicleMovementResult check_move_internal(int16_t vehicle_id,
                                                 PositionLine old_front,
                                                 PositionLine new_front,
                                                 CardinalDirection old_facing,
                                                 CardinalDirection new_facing,
                                                 const Map* map,
                                                 Arena* arena);

VehicleMovementResult vehicle_advance_check(const Vehicle* vehicle,
                                            const Map* map,
                                            DriveDirection drive_dir);

void vehicle_advance(Vehicle* vehicle, Parking* parking, DriveDirection drive_dir);

VehicleMovementResult vehicle_turn_check(const Vehicle* vehicle,
                                         const Map* map,
                                         DriveDirection drive_dir,
                                         SteeringDirection steer_dir);

void vehicle_turn(Vehicle* vehicle,
                  Parking* parking,
                  DriveDirection drive_dir,
                  SteeringDirection steer_dir);

int vehicle_model_load(VehicleModel* model, Arena* arena, const char* file_path) {
    FILE* file = fopen(file_path, "r");
    if (!file) {
        return -1;
    }

    VehicleSize size = VEHICLE_SIZE;

    wchar_t** north_repr = arena_alloc(arena, size.vertical_size.height * sizeof(wchar_t*));
    for (int i = 0; i < size.vertical_size.height; i++) {
        north_repr[i] = arena_alloc(arena, size.vertical_size.width * sizeof(wchar_t));
    }
    model->representations[CARDINAL_DIRECTION_NORTH] = north_repr;

    wchar_t** south_repr = arena_alloc(arena, size.vertical_size.height * sizeof(wchar_t*));
    for (int i = 0; i < size.vertical_size.height; i++) {
        south_repr[i] = arena_alloc(arena, size.vertical_size.width * sizeof(wchar_t));
    }
    model->representations[CARDINAL_DIRECTION_SOUTH] = south_repr;

    wchar_t** east_repr = arena_alloc(arena, size.horizontal_size.height * sizeof(wchar_t*));
    for (int i = 0; i < size.horizontal_size.height; i++) {
        east_repr[i] = arena_alloc(arena, size.horizontal_size.width * sizeof(wchar_t));
    }
    model->representations[CARDINAL_DIRECTION_EAST] = east_repr;

    wchar_t** west_repr = arena_alloc(arena, size.horizontal_size.height * sizeof(wchar_t*));
    for (int i = 0; i < size.horizontal_size.height; i++) {
        west_repr[i] = arena_alloc(arena, size.horizontal_size.width * sizeof(wchar_t));
    }
    model->representations[CARDINAL_DIRECTION_WEST] = west_repr;

    CardinalDirection current_direction = CARDINAL_DIRECTION_NORTH;
    int row = 0;
    Size current_size = { .width = 0, .height = 0 };

    wchar_t wline[LINE_BUFFER_SIZE];

    static const wchar_t* DIR_MARKER_NORTH = L"NORTH";
    static const wchar_t* DIR_MARKER_SOUTH = L"SOUTH";
    static const wchar_t* DIR_MARKER_EAST = L"EAST";
    static const wchar_t* DIR_MARKER_WEST = L"WEST";

    while (fgetws(wline, LINE_BUFFER_SIZE, file)) {
        // Handle direction declaration
        if (wcsncmp(wline, DIR_MARKER_NORTH, wcslen(DIR_MARKER_NORTH)) == 0) {
            current_direction = CARDINAL_DIRECTION_NORTH;
            current_size = size.vertical_size;
            row = 0;
            continue;
        } else if (wcsncmp(wline, DIR_MARKER_SOUTH, wcslen(DIR_MARKER_SOUTH)) == 0) {
            current_direction = CARDINAL_DIRECTION_SOUTH;
            current_size = size.vertical_size;
            row = 0;
            continue;
        } else if (wcsncmp(wline, DIR_MARKER_EAST, wcslen(DIR_MARKER_EAST)) == 0) {
            current_direction = CARDINAL_DIRECTION_EAST;
            current_size = size.horizontal_size;
            row = 0;
            continue;
        } else if (wcsncmp(wline, DIR_MARKER_WEST, wcslen(DIR_MARKER_WEST)) == 0) {
            current_direction = CARDINAL_DIRECTION_WEST;
            current_size = size.horizontal_size;
            row = 0;
            continue;
        }

        if (wline[0] == L'\n' || wline[0] == L'\r' || wline[0] == L':') {
            continue;
        }

        if (row >= current_size.height) {
            continue;
        }

        size_t line_len = wcslen(wline);
        if (line_len < current_size.width) {
            LOG_ERROR("VEHICLE - LOAD MODEL | LINE LENGTH IS LESS THAN EXPECTED WIDTH");
            fclose(file);
            return -1;
        }

        wchar_t** representation = model->representations[current_direction];
        for (int i = 0; i < current_size.width; i++) {
            representation[row][i] = wline[i];
        }
        row++;
    }

    if (row != current_size.height) {
        fclose(file);
        return -1;
    }

    fclose(file);

    return 0;
}

Size vehicle_get_size(const CardinalDirection facing) {
    if (facing == CARDINAL_DIRECTION_NORTH || facing == CARDINAL_DIRECTION_SOUTH) {
        return VEHICLE_SIZE.vertical_size;
    }
    return VEHICLE_SIZE.horizontal_size;
}

void vehicle_set_road_occupancy(const Vehicle* vehicle, Arena* arena, Map* map, bool occupied) {
    PositionLine front = vehicle->front;
    PositionLine rear = vehicle_get_rear_line(vehicle->facing, front);
    CardinalDirection facing = vehicle->facing;
    CellPtrArray cells;
    DYNAMIC_ARRAY_INIT(cells);

    Position min, max;
    get_vehicle_bounds(facing, &front, &rear, &min, &max);
    map_collect_cells(map, arena, min, max, &cells);

    for (size_t i = 0; i < DYNAMIC_ARRAY_COUNT(cells); i++) {
        Cell* cell = DYNAMIC_ARRAY_GET(cells, i);
        if (cell->type == ROAD) {
            cell->data.road.occupied_by = occupied ? vehicle->id : SLOT_UNOCCUPIED;
        }
    }
}

PositionLine vehicle_get_rear_line(CardinalDirection facing, PositionLine front) {
    Size vehicle_size = vehicle_get_size(facing);
    PositionLine rear = front;

    switch (facing) {
        case CARDINAL_DIRECTION_NORTH:
            rear.start = (Position){ .x = rear.start.x,
                                     .y = (uint16_t)(rear.start.y + vehicle_size.height - 1) };
            rear.end =
              (Position){ .x = rear.end.x, .y = (uint16_t)(rear.end.y + vehicle_size.height - 1) };
            break;
        case CARDINAL_DIRECTION_SOUTH:
            rear.start = (Position){ .x = rear.start.x,
                                     .y = (uint16_t)(rear.start.y - vehicle_size.height + 1) };
            rear.end =
              (Position){ .x = rear.end.x, .y = (uint16_t)(rear.end.y - vehicle_size.height + 1) };
            break;
        case CARDINAL_DIRECTION_EAST:
            rear.start = (Position){ .x = (uint16_t)(rear.start.x - vehicle_size.width + 1),
                                     .y = rear.start.y };
            rear.end =
              (Position){ .x = (uint16_t)(rear.end.x - vehicle_size.width + 1), .y = rear.end.y };
            break;
        case CARDINAL_DIRECTION_WEST:
            rear.start = (Position){ .x = (uint16_t)(rear.start.x + vehicle_size.width - 1),
                                     .y = rear.start.y };
            rear.end =
              (Position){ .x = (uint16_t)(rear.end.x + vehicle_size.width - 1), .y = rear.end.y };
            break;
    }
    return rear;
}

VehicleMovementResult vehicle_check_move(const Vehicle* vehicle, const Map* map, Move move) {
    switch (move.steer_dir) {
        case STEER_RIGHT:
            return vehicle_turn_check(vehicle, map, move.drive_dir, STEER_RIGHT);
        case STEER_LEFT:
            return vehicle_turn_check(vehicle, map, move.drive_dir, STEER_LEFT);
        case STEER_STRAIGHT:
            return vehicle_advance_check(vehicle, map, move.drive_dir);
        default:
            EXIT_WITH_MESSAGE("VEHICLE - CHECK MOVE | INVALID STEER DIRECTION");
    }
}

void vehicle_move(Vehicle* vehicle, Parking* parking, Move move) {
    vehicle->blocked_patience = 0;
    switch (move.steer_dir) {
        case STEER_RIGHT:
            assert(vehicle_turn_check(vehicle, parking->map, move.drive_dir, STEER_RIGHT).kind ==
                   VEHICLE_MOVEMENT_RESULT_SUCCESS);
            vehicle_turn(vehicle, parking, move.drive_dir, STEER_RIGHT);
            break;
        case STEER_LEFT:
            assert(vehicle_turn_check(vehicle, parking->map, move.drive_dir, STEER_LEFT).kind ==
                   VEHICLE_MOVEMENT_RESULT_SUCCESS);
            vehicle_turn(vehicle, parking, move.drive_dir, STEER_LEFT);
            break;
        case STEER_STRAIGHT:
            assert(vehicle_advance_check(vehicle, parking->map, move.drive_dir).kind ==
                   VEHICLE_MOVEMENT_RESULT_SUCCESS);
            vehicle_advance(vehicle, parking, move.drive_dir);
            break;
    }
}

static VehicleMovementResult check_move_internal(int16_t vehicle_id,
                                                 PositionLine old_front,
                                                 PositionLine new_front,
                                                 CardinalDirection old_facing,
                                                 CardinalDirection new_facing,
                                                 const Map* map,
                                                 Arena* arena) {
    assert(arena != NULL);
    assert(map != NULL);

    if (!map_is_position_line_valid(map, new_front)) {
        return (VehicleMovementResult){ .kind = VEHICLE_MOVEMENT_RESULT_INVALID_POSITION };
    }

    if (!are_cells_in_position_line_same(new_front, map, arena)) {
        return (VehicleMovementResult){ .kind = VEHICLE_MOVEMENT_RESULT_CANNOT_MOVE };
    }

    PositionLine new_rear = vehicle_get_rear_line(new_facing, new_front);
    if (!are_cells_in_position_line_same(new_rear, map, arena)) {
        return (VehicleMovementResult){ .kind = VEHICLE_MOVEMENT_RESULT_CANNOT_MOVE };
    }

    Cell* from_cell = &map->cells[old_front.start.y][old_front.start.x];
    Cell* to_cell = &map->cells[new_front.start.y][new_front.start.x];

    if (!cell_type_can_move_from_to(from_cell->type, to_cell->type)) {
        return (VehicleMovementResult){ .kind = VEHICLE_MOVEMENT_RESULT_CANNOT_MOVE };
    }

    if (to_cell->type == ROAD) {
        if (from_cell->type == ROAD) {
            if (!can_move_between_roads(from_cell->data.road.direction,
                                        to_cell->data.road.direction)) {
                return (VehicleMovementResult){ .kind = VEHICLE_MOVEMENT_RESULT_CANNOT_MOVE };
            }
        }

        if (!can_move_from_cardinal_to_direction(new_facing, to_cell->data.road.direction)) {
            return (VehicleMovementResult){ .kind = VEHICLE_MOVEMENT_RESULT_CANNOT_MOVE };
        }
    }

    PositionLine old_rear = vehicle_get_rear_line(old_facing, old_front);
    Cell* from_rear_cell = &map->cells[old_rear.start.y][old_rear.start.x];
    Cell* to_rear_cell = &map->cells[new_rear.start.y][new_rear.start.x];

    if (!cell_type_can_move_from_to(from_rear_cell->type, to_rear_cell->type)) {
        return (VehicleMovementResult){ .kind = VEHICLE_MOVEMENT_RESULT_CANNOT_MOVE };
    }

    if (to_rear_cell->type == ROAD && from_rear_cell->type == ROAD) {
        if (!can_move_between_roads(from_rear_cell->data.road.direction,
                                    to_rear_cell->data.road.direction)) {
            return (VehicleMovementResult){ .kind = VEHICLE_MOVEMENT_RESULT_CANNOT_MOVE };
        }
    }

    CellPtrArray cells;
    DYNAMIC_ARRAY_INIT(cells);
    Position min, max;
    get_vehicle_bounds(new_facing, &new_front, &new_rear, &min, &max);
    map_collect_cells(map, arena, min, max, &cells);
    for (size_t i = 0; i < DYNAMIC_ARRAY_COUNT(cells); i++) {
        Cell* cell = DYNAMIC_ARRAY_GET(cells, i);
        if (!cell_can_move_into(cell, vehicle_id)) {
            return (VehicleMovementResult){ .kind = VEHICLE_MOVEMENT_RESULT_BLOCKED,
                                            .data = { .blocked = {
                                                        .blocked_by = cell->data.road.occupied_by,
                                                        .blocked_cell_type = cell->type } } };
        }
    }

    return (VehicleMovementResult){ .kind = VEHICLE_MOVEMENT_RESULT_SUCCESS,
                                    .data = { .success = {
                                                .new_front = new_front,
                                                .new_facing = new_facing,
                                                .new_front_cell_type = to_cell->type,
                                              } } };
}

VehicleMovementResult vehicle_advance_check(const Vehicle* vehicle,
                                            const Map* map,
                                            DriveDirection drive_dir) {
    PositionLine old_front = vehicle->front;

    int16_t dx, dy;
    dir_to_delta(vehicle->facing, &dx, &dy);
    if (drive_dir == DRIVE_REVERSE) {
        dx = (int16_t)-dx;
        dy = (int16_t)-dy;
    }

    PositionLine new_front = move_line(vehicle->front, dx, dy);

    Arena* temp_arena = scratch_arena_get();

    VehicleMovementResult result = check_move_internal(
      vehicle->id, old_front, new_front, vehicle->facing, vehicle->facing, map, temp_arena);

    arena_clear(temp_arena);

    return result;
}

void vehicle_advance(Vehicle* vehicle, Parking* parking, DriveDirection drive_dir) {
    Map* map = parking->map;
    assert(vehicle_advance_check(vehicle, map, drive_dir).kind == VEHICLE_MOVEMENT_RESULT_SUCCESS);

    int16_t dx, dy;
    PositionLine old_rear;
    if (drive_dir == DRIVE_REVERSE) {
        dir_to_delta(opposite_cardinal_direction(vehicle->facing), &dx, &dy);
        old_rear = vehicle->front;
    } else {
        dir_to_delta(vehicle->facing, &dx, &dy);
        old_rear = vehicle_get_rear_line(vehicle->facing, vehicle->front);
    }

    Arena* temp_arena = scratch_arena_get();

    PositionArray dirty_positions;
    DYNAMIC_ARRAY_INIT(dirty_positions);
    map_collect_positions_from_line(map, temp_arena, old_rear, &dirty_positions);
    for (size_t i = 0; i < DYNAMIC_ARRAY_COUNT(dirty_positions); i++) {
        dirty_tracker_mark_cell(&parking->dirty_tracker, DYNAMIC_ARRAY_GET(dirty_positions, i));
    }

    CellPtrArray old_line_cells;
    DYNAMIC_ARRAY_INIT(old_line_cells);
    map_collect_cells_from_line(map, temp_arena, old_rear, &old_line_cells);
    for (size_t i = 0; i < DYNAMIC_ARRAY_COUNT(old_line_cells); i++) {
        Cell* cell = DYNAMIC_ARRAY_GET(old_line_cells, i);
        if (cell->type == ROAD) {
            cell->data.road.occupied_by = SLOT_UNOCCUPIED;
        }
    }

    vehicle->front = move_line(vehicle->front, dx, dy);

    PositionLine new_front_line = drive_dir == DRIVE_REVERSE
                                    ? vehicle_get_rear_line(vehicle->facing, vehicle->front)
                                    : vehicle->front;
    CellPtrArray new_line_cells;
    DYNAMIC_ARRAY_INIT(new_line_cells);
    map_collect_cells_from_line(map, temp_arena, new_front_line, &new_line_cells);
    for (size_t i = 0; i < DYNAMIC_ARRAY_COUNT(new_line_cells); i++) {
        Cell* cell = DYNAMIC_ARRAY_GET(new_line_cells, i);
        if (cell->type == ROAD) {
            cell->data.road.occupied_by = vehicle->id;
        }
    }

    arena_clear(temp_arena);
}

void vehicle_turn_position(const PositionLine* vehicle_front,
                           const CardinalDirection* vehicle_facing,
                           SteeringDirection direction,
                           PositionLine* new_front,
                           CardinalDirection* new_facing) {
    *new_front = *vehicle_front;
    Size new_vehicle_size;

    switch (*vehicle_facing) {
        case CARDINAL_DIRECTION_NORTH:
            new_vehicle_size = VEHICLE_SIZE.horizontal_size;
            switch (direction) {
                case STEER_RIGHT:
                    new_front->end.x++;
                    new_front->start.x = new_front->end.x;
                    new_front->end.y = (uint16_t)(new_front->start.y + new_vehicle_size.height - 1);
                    // Start y doesn't change
                    *new_facing = CARDINAL_DIRECTION_EAST;
                    break;
                case STEER_LEFT:
                    new_front->start.x--;
                    new_front->end.x = new_front->start.x;
                    new_front->start.y = (uint16_t)(new_front->end.y + new_vehicle_size.height - 1);
                    // End x doesn't change
                    *new_facing = CARDINAL_DIRECTION_WEST;
                    break;
                case STEER_STRAIGHT:
                    break;
            }
            break;
        case CARDINAL_DIRECTION_SOUTH:
            new_vehicle_size = VEHICLE_SIZE.horizontal_size;
            switch (direction) {
                case STEER_RIGHT:
                    new_front->end.x--;
                    new_front->start.x = new_front->end.x;
                    new_front->end.y = (uint16_t)(new_front->end.y - new_vehicle_size.height + 1);
                    // Start y doesn't change
                    *new_facing = CARDINAL_DIRECTION_WEST;
                    break;
                case STEER_LEFT:
                    new_front->start.x++;
                    new_front->end.x = new_front->start.x;
                    new_front->start.y =
                      (uint16_t)(new_front->start.y - new_vehicle_size.height + 1);
                    // End y doesn't change
                    *new_facing = CARDINAL_DIRECTION_EAST;
                    break;
                case STEER_STRAIGHT:
                    break;
            }
            break;
        case CARDINAL_DIRECTION_EAST:
            new_vehicle_size = VEHICLE_SIZE.vertical_size;
            switch (direction) {
                case STEER_RIGHT:
                    new_front->end.y++;
                    new_front->start.y = new_front->end.y;
                    new_front->end.x = (uint16_t)(new_front->start.x - new_vehicle_size.width + 1);
                    // Start x doesn't change
                    *new_facing = CARDINAL_DIRECTION_SOUTH;
                    break;
                case STEER_LEFT:
                    new_front->start.y--;
                    new_front->end.y = new_front->start.y;
                    new_front->start.x = (uint16_t)(new_front->end.x - new_vehicle_size.width + 1);
                    // End x doesn't change
                    *new_facing = CARDINAL_DIRECTION_NORTH;
                    break;
                case STEER_STRAIGHT:
                    break;
            }
            break;
        case CARDINAL_DIRECTION_WEST:
            new_vehicle_size = VEHICLE_SIZE.vertical_size;
            switch (direction) {
                case STEER_RIGHT:
                    new_front->end.y--;
                    new_front->start.y = new_front->end.y;
                    new_front->end.x = (uint16_t)(new_front->start.x + new_vehicle_size.width - 1);
                    // Start x doesn't change
                    *new_facing = CARDINAL_DIRECTION_NORTH;
                    break;
                case STEER_LEFT:
                    new_front->start.y++;
                    new_front->end.y = new_front->start.y;
                    new_front->start.x = (uint16_t)(new_front->end.x + new_vehicle_size.width - 1);
                    // End x doesn't change
                    *new_facing = CARDINAL_DIRECTION_SOUTH;
                    break;
                case STEER_STRAIGHT:
                    break;
            }
            break;
        default:
            break;
    }
}

static void apply_reverse_turn(PositionLine* front,
                               CardinalDirection* facing,
                               SteeringDirection direction) {
    // When reversing, we need to turn 3 times to get back to the original position
    const int REVERSE_STEER_COUNT = 3;

    SteeringDirection opposite_direction;
    switch (direction) {
        case STEER_RIGHT:
            opposite_direction = STEER_LEFT;
            break;
        case STEER_LEFT:
            opposite_direction = STEER_RIGHT;
            break;
        case STEER_STRAIGHT:
            opposite_direction = STEER_STRAIGHT;
            break;
    }

    for (int i = 0; i < REVERSE_STEER_COUNT; i++) {
        vehicle_turn_position(front, facing, opposite_direction, front, facing);
    }
}

VehicleMovementResult vehicle_turn_check(const Vehicle* vehicle,
                                         const Map* map,
                                         DriveDirection drive_dir,
                                         SteeringDirection steer_dir) {
    PositionLine new_front = vehicle->front;
    CardinalDirection new_facing = vehicle->facing;

    if (drive_dir == DRIVE_REVERSE) {
        apply_reverse_turn(&new_front, &new_facing, steer_dir);
    } else {
        vehicle_turn_position(
          &vehicle->front, &vehicle->facing, steer_dir, &new_front, &new_facing);
    }

    Arena* temp_arena = scratch_arena_get();
    VehicleMovementResult result = check_move_internal(
      vehicle->id, vehicle->front, new_front, vehicle->facing, new_facing, map, temp_arena);
    arena_clear(temp_arena);

    return result;
}

void vehicle_turn(Vehicle* vehicle,
                  Parking* parking,
                  DriveDirection drive_dir,
                  SteeringDirection steer_dir) {
    Map* map = parking->map;
    assert(vehicle_turn_check(vehicle, map, drive_dir, steer_dir).kind ==
           VEHICLE_MOVEMENT_RESULT_SUCCESS);

    Arena* temp_arena = scratch_arena_get();

    PositionArray dirty_positions;
    DYNAMIC_ARRAY_INIT(dirty_positions);
    PositionLine old_rear = vehicle_get_rear_line(vehicle->facing, vehicle->front);
    Position min, max;
    get_vehicle_bounds(vehicle->facing, &vehicle->front, &old_rear, &min, &max);
    map_collect_positions(map, temp_arena, min, max, &dirty_positions);
    for (size_t i = 0; i < DYNAMIC_ARRAY_COUNT(dirty_positions); i++) {
        dirty_tracker_mark_cell(&parking->dirty_tracker, DYNAMIC_ARRAY_GET(dirty_positions, i));
    }

    vehicle_set_road_occupancy(vehicle, temp_arena, map, false);

    PositionLine new_front = vehicle->front;
    CardinalDirection new_facing = vehicle->facing;

    if (drive_dir == DRIVE_REVERSE) {
        apply_reverse_turn(&new_front, &new_facing, steer_dir);
    } else {
        vehicle_turn_position(
          &vehicle->front, &vehicle->facing, steer_dir, &new_front, &new_facing);
    }

    vehicle->front = new_front;
    vehicle->facing = new_facing;

    vehicle_set_road_occupancy(vehicle, temp_arena, map, true);
    arena_clear(temp_arena);
}

bool vehicle_is_in_position_line(const Vehicle* vehicle,
                                 PositionLine line,
                                 Map* map,
                                 Arena* arena) {
    CellPtrArray line_cells;
    CellPtrArray vehicle_cells;
    DYNAMIC_ARRAY_INIT(line_cells);
    DYNAMIC_ARRAY_INIT(vehicle_cells);
    map_collect_cells_from_line(map, arena, line, &line_cells);
    map_collect_cells_from_line(map, arena, vehicle->front, &vehicle_cells);
    for (size_t i = 0; i < DYNAMIC_ARRAY_COUNT(line_cells); i++) {
        Cell* line_cell = DYNAMIC_ARRAY_GET(line_cells, i);
        for (size_t j = 0; j < DYNAMIC_ARRAY_COUNT(vehicle_cells); j++) {
            Cell* vehicle_cell = DYNAMIC_ARRAY_GET(vehicle_cells, j);
            if (cell_equals(line_cell, vehicle_cell)) {
                return true;
            }
        }
    }

    return false;
}

static PositionLine move_line(PositionLine line, int16_t dx, int16_t dy) {
    int32_t x1 = (int32_t)line.start.x + dx;
    int32_t y1 = (int32_t)line.start.y + dy;
    int32_t x2 = (int32_t)line.end.x + dx;
    int32_t y2 = (int32_t)line.end.y + dy;

    return (PositionLine){ .start = { .x = (uint16_t)x1, .y = (uint16_t)y1 },
                           .end = { .x = (uint16_t)x2, .y = (uint16_t)y2 } };
}

static void dir_to_delta(CardinalDirection dir, int16_t* dx, int16_t* dy) {
    switch (dir) {
        case CARDINAL_DIRECTION_NORTH:
            *dx = 0;
            *dy = -1;
            break;
        case CARDINAL_DIRECTION_SOUTH:
            *dx = 0;
            *dy = 1;
            break;
        case CARDINAL_DIRECTION_EAST:
            *dx = 1;
            *dy = 0;
            break;
        case CARDINAL_DIRECTION_WEST:
            *dx = -1;
            *dy = 0;
            break;
        default:
            EXIT_WITH_MESSAGE("VEHICLE - DIR TO DELTA | INVALID CARDINAL DIRECTION");
            break;
    }
}

static void get_vehicle_bounds(const CardinalDirection facing,
                               const PositionLine* front,
                               const PositionLine* rear,
                               Position* min,
                               Position* max) {
    assert(front != NULL);
    assert(rear != NULL);
    assert(min != NULL);
    assert(max != NULL);

    switch (facing) {
        case CARDINAL_DIRECTION_NORTH:
            min->y = front->start.y;
            max->y = rear->end.y;
            min->x = front->start.x;
            max->x = front->end.x;
            break;
        case CARDINAL_DIRECTION_SOUTH:
            min->y = rear->end.y;
            max->y = front->end.y;
            min->x = rear->end.x;
            max->x = rear->start.x;
            break;
        case CARDINAL_DIRECTION_EAST:
            min->y = front->start.y;
            max->y = front->end.y;
            min->x = rear->end.x;
            max->x = front->start.x;
            break;
        case CARDINAL_DIRECTION_WEST:
            min->y = rear->end.y;
            max->y = rear->start.y;
            min->x = front->start.x;
            max->x = rear->end.x;
            break;
        default:
            EXIT_WITH_MESSAGE("VEHICLE - GET VEHICLE BOUNDS | INVALID CARDINAL DIRECTION");
            break;
    }
}

static bool are_cells_in_position_line_same(PositionLine line, const Map* map, Arena* arena) {
    CellPtrArray cells;
    DYNAMIC_ARRAY_INIT(cells);
    map_collect_cells_from_line(map, arena, line, &cells);
    if (DYNAMIC_ARRAY_COUNT(cells) == 0) {
        EXIT_WITH_MESSAGE("ARE CELLS IN POSITION LINE SAME | NO CELLS");
        return false;
    }
    for (size_t i = 1; i < DYNAMIC_ARRAY_COUNT(cells); i++) {
        if (!cell_equals(DYNAMIC_ARRAY_GET(cells, i), DYNAMIC_ARRAY_GET(cells, 0))) {
            return false;
        }
    }
    return true;
}
