#include "vehicle.h"
#include "core/map/cell.h"
#include "core/map/direction.h"
#include "core/utils/scratch_arena.h"
#include "lib/collection/dynamic_array.h"
#include "lib/coords/position.h"
#include "lib/logger/logger.h"
#include "lib/utils/math.h"
#include <assert.h>
#include <stdio.h>
#include <wchar.h>

#define LINE_BUFFER_SIZE 32

typedef Cell* CellPtr;
DYNAMIC_ARRAY_DEFINE(CellPtr);

static PositionLine move_line(PositionLine line, int16_t dx, int16_t dy);
static void dir_to_delta(CardinalDirection dir, int16_t* dx, int16_t* dy);
static void collect_cells(const CardinalDirection facing,
                          const PositionLine* front,
                          const PositionLine* rear,
                          Map* map,
                          Arena* arena,
                          CellPtrArray* cells);
static void collect_cells_from_line(PositionLine line, Map* map, Arena* arena, CellPtrArray* cells);
static VehicleMovementResult move_check(Size vehicle_size,
                                        PositionLine old_front,
                                        PositionLine new_front,
                                        CardinalDirection facing,
                                        Map* map,
                                        Arena* arena);
static inline TurnDirection opposite_turn_direction(TurnDirection direction);
static inline CardinalDirection opposite_cardinal_direction(CardinalDirection direction);

const VehicleSize VEHICLE_TYPE_SIZE[VEHICLE_TYPE_COUNT] = {
    [VEHICLE_TYPE_CAR] = { .horizontal_size = { .width = 5, .height = 3 },
                           .vertical_size = { .width = 4, .height = 4 } },
};

int vehicle_model_load(VehicleModel* model, Arena* arena, VehicleType type, const char* file_path) {
    model->type = type;

    FILE* file = fopen(file_path, "r");
    if (!file) {
        return -1;
    }

    VehicleSize size = VEHICLE_TYPE_SIZE[type];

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

Size vehicle_get_size(const Vehicle* vehicle) {
    if (vehicle->facing == CARDINAL_DIRECTION_NORTH ||
        vehicle->facing == CARDINAL_DIRECTION_SOUTH) {
        return VEHICLE_TYPE_SIZE[vehicle->type].vertical_size;
    }
    return VEHICLE_TYPE_SIZE[vehicle->type].horizontal_size;
}

void vehicle_set_road_occupancy(const Vehicle* vehicle, Map* map, bool occupied) {
    PositionLine front = vehicle->front;
    PositionLine rear = vehicle_get_rear_line(vehicle->facing, vehicle_get_size(vehicle), front);
    CardinalDirection facing = vehicle->facing;
    CellPtrArray cells;
    DYNAMIC_ARRAY_INIT(cells);

    Arena* temp_arena = scratch_arena_get();
    collect_cells(facing, &front, &rear, map, temp_arena, &cells);
    arena_clear(temp_arena);

    for (size_t i = 0; i < DYNAMIC_ARRAY_COUNT(cells); i++) {
        Cell* cell = DYNAMIC_ARRAY_GET(cells, i);
        if (cell->type == ROAD) {
            cell->data.road.occupied = occupied;
        }
    }
}

static VehicleMovementResult move_check(Size vehicle_size,
                                        PositionLine old_front,
                                        PositionLine new_front,
                                        CardinalDirection facing,
                                        Map* map,
                                        Arena* arena) {
    assert(arena != NULL);
    assert(map != NULL);

    LOG_DEBUG("VEHICLE - MOVE CHECK (X %d, Y %d) <-> (X %d, Y %d)",
              old_front.start.x,
              old_front.start.y,
              old_front.end.x,
              old_front.end.y);

    if (!map_is_position_line_valid(map, new_front)) {
        LOG_ERROR("VEHICLE - MOVE CHECK | INVALID POSITION");
        return VEHICLE_MOVEMENT_RESULT_INVALID_POSITION;
    }

    CellPtrArray front_old_cells;
    DYNAMIC_ARRAY_INIT(front_old_cells);
    collect_cells_from_line(old_front, map, arena, &front_old_cells);
    assert(DYNAMIC_ARRAY_COUNT(front_old_cells) > 0);

    CellPtrArray front_new_cells;
    DYNAMIC_ARRAY_INIT(front_new_cells);
    collect_cells_from_line(new_front, map, arena, &front_new_cells);
    assert(DYNAMIC_ARRAY_COUNT(front_new_cells) > 0);

    for (size_t i = 1; i < DYNAMIC_ARRAY_COUNT(front_new_cells); i++) {
        if (!cell_equals(DYNAMIC_ARRAY_GET(front_new_cells, i),
                         DYNAMIC_ARRAY_GET(front_new_cells, 0))) {
            LOG_ERROR("VEHICLE - MOVE CHECK | NEW FRONT CELLS HAVE DIFFERENT TYPES");
            return VEHICLE_MOVEMENT_RESULT_CANNOT_MOVE;
        }
    }

    Cell* from_cell = DYNAMIC_ARRAY_GET(front_old_cells, 0);
    Cell* to_cell = DYNAMIC_ARRAY_GET(front_new_cells, 0);

    if (!cell_type_can_move_from_to(from_cell->type, to_cell->type)) {
        LOG_ERROR("VEHICLE - MOVE CHECK | CANNOT MOVE FROM OLD CELL TO NEW CELL");
        return VEHICLE_MOVEMENT_RESULT_CANNOT_MOVE;
    }

    if (to_cell->type == ROAD) {
        if (!can_move_from_cardinal_to_direction(facing, to_cell->data.road.direction)) {
            LOG_ERROR("VEHICLE - MOVE CHECK | INVALID ROAD DIRECTION");
            return VEHICLE_MOVEMENT_RESULT_CANNOT_MOVE;
        }
    }

    CellPtrArray rear_cells;
    DYNAMIC_ARRAY_INIT(rear_cells);
    PositionLine rear = vehicle_get_rear_line(facing, vehicle_size, new_front);
    collect_cells_from_line(rear, map, arena, &rear_cells);
    assert(DYNAMIC_ARRAY_COUNT(rear_cells) > 0);
    CellType rear_cell_type = DYNAMIC_ARRAY_GET(rear_cells, 0)->type;
    for (size_t i = 1; i < DYNAMIC_ARRAY_COUNT(rear_cells); i++) {
        if (DYNAMIC_ARRAY_GET(rear_cells, i)->type != rear_cell_type) {
            LOG_ERROR("VEHICLE - MOVE CHECK | REAR CELLS HAVE DIFFERENT TYPES");
            return VEHICLE_MOVEMENT_RESULT_CANNOT_MOVE;
        }
    }

    CellPtrArray cells;
    DYNAMIC_ARRAY_INIT(cells);
    collect_cells(facing, &new_front, &rear, map, arena, &cells);
    for (size_t i = 0; i < DYNAMIC_ARRAY_COUNT(cells); i++) {
        Cell* cell = DYNAMIC_ARRAY_GET(cells, i);
        if (!cell_type_is_traversable(cell->type)) {
            LOG_ERROR("VEHICLE - MOVE CHECK | BLOCKED CELL");
            return VEHICLE_MOVEMENT_RESULT_BLOCKED;
        }
        if (cell->type == ROAD) {
            if (cell->data.road.occupied) {
                LOG_ERROR("VEHICLE - MOVE CHECK | ROAD CELL OCCUPIED");
                return VEHICLE_MOVEMENT_RESULT_BLOCKED;
            }
        }
    }

    return VEHICLE_MOVEMENT_RESULT_SUCCESS;
}

PositionLine vehicle_get_rear_line(CardinalDirection facing,
                                   Size vehicle_size,
                                   PositionLine front) {
    PositionLine rear = front;
    switch (facing) {
        case CARDINAL_DIRECTION_NORTH:
            rear.start =
              (Position){ .x = rear.start.x + vehicle_size.height - 1, .y = rear.start.y };
            rear.end = (Position){ .x = rear.end.x + vehicle_size.height - 1, .y = rear.end.y };
            break;
        case CARDINAL_DIRECTION_SOUTH:
            rear.start =
              (Position){ .x = rear.start.x - vehicle_size.height + 1, .y = rear.start.y };
            rear.end = (Position){ .x = rear.end.x - vehicle_size.height + 1, .y = rear.end.y };
            break;
        case CARDINAL_DIRECTION_EAST:
            rear.start =
              (Position){ .x = rear.start.x, .y = rear.start.y - vehicle_size.width + 1 };
            rear.end = (Position){ .x = rear.end.x, .y = rear.end.y - vehicle_size.width + 1 };
            break;
        case CARDINAL_DIRECTION_WEST:
            rear.start =
              (Position){ .x = rear.start.x, .y = rear.start.y + vehicle_size.width - 1 };
            rear.end = (Position){ .x = rear.end.x, .y = rear.end.y + vehicle_size.width - 1 };
            break;
    }
    return rear;
}

VehicleMovementResult vehicle_advance_check(const Vehicle* vehicle,
                                            Map* map,
                                            MovementDirection movement_dir) {
    Size vehicle_size = vehicle_get_size(vehicle);
    PositionLine reference_line;
    CardinalDirection effective_facing;
    if (movement_dir == MOVEMENT_REVERSE) {
        reference_line = vehicle_get_rear_line(vehicle->facing, vehicle_size, vehicle->front);
        effective_facing = opposite_cardinal_direction(vehicle->facing);
    } else {
        reference_line = vehicle->front;
        effective_facing = vehicle->facing;
    }

    int16_t dx, dy;
    dir_to_delta(effective_facing, &dx, &dy);

    LOG_DEBUG("VEHICLE - FROM (X %d, Y %d) <-> (X %d, Y %d)",
              reference_line.start.x,
              reference_line.start.y,
              reference_line.end.x,
              reference_line.end.y);

    PositionLine new_reference = move_line(reference_line, dx, dy);

    LOG_DEBUG("VEHICLE - TO (X %d, Y %d) <-> (X %d, Y %d)",
              new_reference.start.x,
              new_reference.start.y,
              new_reference.end.x,
              new_reference.end.y);

    Arena* temp_arena = scratch_arena_get();

    VehicleMovementResult result =
      move_check(vehicle_size, reference_line, new_reference, effective_facing, map, temp_arena);

    arena_clear(temp_arena);

    return result;
}

void vehicle_advance(Vehicle* vehicle, Map* map, MovementDirection movement_dir) {
    assert(vehicle_advance_check(vehicle, map, movement_dir) == VEHICLE_MOVEMENT_RESULT_SUCCESS);

    int16_t dx, dy;
    if (movement_dir == MOVEMENT_REVERSE) {
        dir_to_delta(opposite_cardinal_direction(vehicle->facing), &dx, &dy);
    } else {
        dir_to_delta(vehicle->facing, &dx, &dy);
    }

    vehicle->front = move_line(vehicle->front, dx, dy);
    vehicle->movement_dir = movement_dir;
}

Size vehicle_turn_position(const VehicleType vehicle_type,
                           const PositionLine* vehicle_front,
                           const CardinalDirection* vehicle_facing,
                           TurnDirection direction,
                           PositionLine* new_front,
                           CardinalDirection* new_facing) {
    *new_front = *vehicle_front;
    Size new_vehicle_size;

    switch (*vehicle_facing) {
        case CARDINAL_DIRECTION_NORTH:
            new_vehicle_size = VEHICLE_TYPE_SIZE[vehicle_type].horizontal_size;
            switch (direction) {
                case TURN_RIGHT:
                    new_front->end.y++;
                    new_front->start.y = new_front->end.y;
                    new_front->end.x = new_front->start.x + new_vehicle_size.height - 1;
                    // Start x doesn't change
                    *new_facing = CARDINAL_DIRECTION_EAST;
                    break;
                case TURN_LEFT:
                    new_front->start.y--;
                    new_front->end.y = new_front->start.y;
                    new_front->start.x = new_front->end.x + new_vehicle_size.height - 1;
                    // End y doesn't change
                    *new_facing = CARDINAL_DIRECTION_WEST;
                    break;
            }
            break;
        case CARDINAL_DIRECTION_SOUTH:
            new_vehicle_size = VEHICLE_TYPE_SIZE[vehicle_type].horizontal_size;
            switch (direction) {
                case TURN_RIGHT:
                    new_front->end.y--;
                    new_front->start.y = new_front->end.y;
                    new_front->end.x = new_front->end.x - new_vehicle_size.height + 1;
                    // Start x doesn't change
                    *new_facing = CARDINAL_DIRECTION_WEST;
                    break;
                case TURN_LEFT:
                    new_front->start.y++;
                    new_front->end.y = new_front->start.y;
                    new_front->start.x = new_front->start.x - new_vehicle_size.height + 1;
                    // End x doesn't change
                    *new_facing = CARDINAL_DIRECTION_EAST;
                    break;
            }
            break;
        case CARDINAL_DIRECTION_EAST:
            new_vehicle_size = VEHICLE_TYPE_SIZE[vehicle_type].vertical_size;
            switch (direction) {
                case TURN_RIGHT:
                    new_front->end.x++;
                    new_front->start.x = new_front->end.x;
                    new_front->end.y = new_front->start.y - new_vehicle_size.width + 1;
                    // Start y doesn't change
                    *new_facing = CARDINAL_DIRECTION_SOUTH;
                    break;
                case TURN_LEFT:
                    new_front->start.x--;
                    new_front->end.x = new_front->start.x;
                    new_front->start.y = new_front->end.y - new_vehicle_size.width + 1;
                    // End y doesn't change
                    *new_facing = CARDINAL_DIRECTION_NORTH;
                    break;
            }
            break;
        case CARDINAL_DIRECTION_WEST:
            new_vehicle_size = VEHICLE_TYPE_SIZE[vehicle_type].vertical_size;
            switch (direction) {
                case TURN_RIGHT:
                    new_front->end.x--;
                    new_front->start.x = new_front->end.x;
                    new_front->end.y = new_front->start.y + new_vehicle_size.width - 1;
                    // Start y doesn't change
                    *new_facing = CARDINAL_DIRECTION_NORTH;
                    break;
                case TURN_LEFT:
                    new_front->start.x++;
                    new_front->end.x = new_front->start.x;
                    new_front->start.y = new_front->end.y + new_vehicle_size.width - 1;
                    // End y doesn't change
                    *new_facing = CARDINAL_DIRECTION_SOUTH;
                    break;
            }
            break;
        default:
            break;
    }

    return new_vehicle_size;
}

static Size apply_reverse_turn(VehicleType type,
                               PositionLine* front,
                               CardinalDirection* facing,
                               TurnDirection direction) {
    // When reversing, we need to turn 3 times to get back to the original position
    const int REVERSE_TURN_COUNT = 3;
    Size vehicle_size;
    for (int i = 0; i < REVERSE_TURN_COUNT; i++) {
        vehicle_size = vehicle_turn_position(
          type, front, facing, opposite_turn_direction(direction), front, facing);
    }
    return vehicle_size;
}

VehicleMovementResult vehicle_turn_check(const Vehicle* vehicle,
                                         Map* map,
                                         TurnDirection direction) {
    PositionLine new_front = vehicle->front;
    CardinalDirection new_facing = vehicle->facing;
    Size vehicle_size;

    if (vehicle->movement_dir == MOVEMENT_REVERSE) {
        vehicle_size = apply_reverse_turn(vehicle->type, &new_front, &new_facing, direction);
    } else {
        vehicle_size = vehicle_turn_position(
          vehicle->type, &vehicle->front, &vehicle->facing, direction, &new_front, &new_facing);
    }

    Arena* temp_arena = scratch_arena_get();
    VehicleMovementResult result =
      move_check(vehicle_size, vehicle->front, new_front, new_facing, map, temp_arena);
    arena_clear(temp_arena);

    return result;
}

void vehicle_turn(Vehicle* vehicle, Map* map, TurnDirection direction) {
    assert(vehicle_turn_check(vehicle, map, direction) == VEHICLE_MOVEMENT_RESULT_SUCCESS);

    LOG_DEBUG("VEHICLE - TURNING | FROM - (X %d, Y %d) <-> (X %d, Y %d)",
              vehicle->front.start.x,
              vehicle->front.start.y,
              vehicle->front.end.x,
              vehicle->front.end.y);

    PositionLine new_front = vehicle->front;
    CardinalDirection new_facing = vehicle->facing;

    if (vehicle->movement_dir == MOVEMENT_REVERSE) {
        apply_reverse_turn(vehicle->type, &new_front, &new_facing, direction);
    } else {
        vehicle_turn_position(
          vehicle->type, &vehicle->front, &vehicle->facing, direction, &new_front, &new_facing);
    }

    vehicle->front = new_front;
    vehicle->facing = new_facing;

    LOG_DEBUG("VEHICLE - TURNING | TO - (X %d, Y %d) <-> (X %d, Y %d)",
              vehicle->front.start.x,
              vehicle->front.start.y,
              vehicle->front.end.x,
              vehicle->front.end.y);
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
            *dx = -1;
            *dy = 0;
            break;
        case CARDINAL_DIRECTION_SOUTH:
            *dx = 1;
            *dy = 0;
            break;
        case CARDINAL_DIRECTION_EAST:
            *dx = 0;
            *dy = 1;
            break;
        case CARDINAL_DIRECTION_WEST:
            *dx = 0;
            *dy = -1;
            break;
    }
}

void collect_cells(const CardinalDirection facing,
                   const PositionLine* front,
                   const PositionLine* rear,
                   Map* map,
                   Arena* arena,
                   CellPtrArray* cells) {
    assert(front != NULL);
    assert(rear != NULL);
    assert(arena != NULL);
    assert(cells != NULL);
    assert(map != NULL);

    uint16_t min_x, max_x, min_y, max_y;
    switch (facing) {
        case CARDINAL_DIRECTION_NORTH:
            min_x = front->start.x;
            max_x = rear->end.x;
            min_y = front->start.y;
            max_y = front->end.y;
            break;
        case CARDINAL_DIRECTION_SOUTH:
            min_x = rear->end.x;
            max_x = front->end.x;
            min_y = rear->end.y;
            max_y = rear->start.y;
            break;
        case CARDINAL_DIRECTION_EAST:
            min_x = front->start.x;
            max_x = front->end.x;
            min_y = rear->end.y;
            max_y = front->start.y;
            break;
        case CARDINAL_DIRECTION_WEST:
            min_x = rear->end.x;
            max_x = rear->start.x;
            min_y = front->start.y;
            max_y = rear->end.y;
            break;
    }

    for (uint16_t x = min_x; x <= max_x; x++) {
        for (uint16_t y = min_y; y <= max_y; y++) {
            if (!map_is_position_valid(map, (Position){ .x = x, .y = y })) {
                LOG_CRITICAL("VEHICLE - COLLECT CELLS | INVALID POSITION (X %d, Y %d)", x, y);
            }
            DYNAMIC_ARRAY_PUSH(arena, *cells, &map->cells[x][y]);
        }
    }
}

static void collect_cells_from_line(PositionLine line,
                                    Map* map,
                                    Arena* arena,
                                    CellPtrArray* cells) {
    uint16_t min_x = MIN(line.start.x, line.end.x);
    uint16_t max_x = MAX(line.start.x, line.end.x);
    uint16_t min_y = MIN(line.start.y, line.end.y);
    uint16_t max_y = MAX(line.start.y, line.end.y);

    for (uint16_t x = min_x; x <= max_x; x++) {
        for (uint16_t y = min_y; y <= max_y; y++) {
            if (map_is_position_valid(map, (Position){ .x = x, .y = y })) {
                Cell* cell = &map->cells[x][y];
                DYNAMIC_ARRAY_PUSH(arena, *cells, cell);
            }
        }
    }
}

static inline TurnDirection opposite_turn_direction(TurnDirection direction) {
    return (direction == TURN_LEFT) ? TURN_RIGHT : TURN_LEFT;
}

static inline CardinalDirection opposite_cardinal_direction(CardinalDirection direction) {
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
            return CARDINAL_DIRECTION_NORTH;
    }
}
