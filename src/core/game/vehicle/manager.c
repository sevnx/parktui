#include "manager.h"
#include "core/game/vehicle/vehicle.h"
#include "core/map/cell.h"
#include "core/map/direction.h"
#include "core/map/slot.h"
#include "core/utils/scratch_arena.h"
#include "lib/alloc/arena.h"
#include "lib/collection/dynamic_array.h"
#include "lib/coords/position.h"
#include "lib/error/exit.h"
#include "lib/logger/logger.h"
#include "lib/random/random.h"
#include <assert.h>
#include <dirent.h>
#include <limits.h>
#include <string.h>

typedef struct {
    Move move;
    VehicleMovementResult result;
} MoveWithResult;

static const char* VEHICLE_MODEL_DIRECTORY = "resources/vehicles/cars";

static bool is_vehicle_out_of_entrance(Vehicle* vehicle, EntryExitSlot* exit);

/** Returns the index of the parking spot the vehicle is in, -1 if not in a parking spot */
static int16_t get_vehicle_in_parking_spot(Vehicle* vehicle, Parking* parking);

/** Returns the index of the exit the vehicle is in, -1 if not in an exit */
static int16_t get_vehicle_in_exit(Vehicle* vehicle, Parking* parking);

static bool is_position_line_equal(PositionLine line1, PositionLine line2);

static bool is_position_line_same_axis(PositionLine line1,
                                       PositionLine line2,
                                       CardinalDirection facing);

static bool is_vehicle_out_of_parking_slot(Vehicle* vehicle, Parking* parking, ParkingSlot* slot);

static void vehicle_collect_moves(Vehicle* vehicle,
                                  Parking* parking,
                                  MoveWithResult moves[STEER_DIRECTION_COUNT]);

void vehicle_model_list_load(VehicleModelList* list, Arena* arena, const char* directory) {
    LOG_TRACE("VEHICLE - LOAD MODEL LIST | DIRECTORY %s", directory);
    DYNAMIC_ARRAY_INIT(list->models);

    DIR* dir = opendir(directory);
    if (!dir) {
        return;
    }

    struct dirent* entry;
    char filepath[PATH_MAX];
    while ((entry = readdir(dir)) != NULL) {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0)
            continue;

        snprintf(filepath, sizeof(filepath), "%s/%s", directory, entry->d_name);

        VehicleModel model;
        if (vehicle_model_load(&model, arena, filepath) != 0) {
            LOG_ERROR("VEHICLE - LOAD MODEL LIST | FAILED TO LOAD MODEL %s", filepath);
            continue;
        }
        DYNAMIC_ARRAY_PUSH(arena, list->models, model);
    }

    closedir(dir);
}

void vehicle_manager_init(VehicleManager* manager, Arena* arena, SessionState* state) {
    manager->free_head = NULL;
    manager->active_head = NULL;
    manager->active_tail = NULL;
    manager->arena = arena;
#ifdef DEBUG
    manager->manual_vehicle_control = false;
    manager->manual_vehicle = NULL;
    manager->reverse_manual_vehicle_control = false;
#endif
    manager->next_vehicle_id = 0;
    manager->state = state;
}

DYNAMIC_ARRAY_DEFINE(uint16_t);

void vehicle_manager_spawn_vehicle(VehicleManager* manager, Parking* parking, uint32_t timestamp) {
    LOG_TRACE("VEHICLE - SPAWN");

    Arena* temp_arena = scratch_arena_get();

    uint16_tArray entries;
    DYNAMIC_ARRAY_INIT(entries);
    for (uint16_t i = 0; i < parking->entry_count; i++) {
        EntryExitSlot* entry = &parking->entries[i];
        if (entry->slot.occupied_by == SLOT_UNOCCUPIED) {
            DYNAMIC_ARRAY_PUSH(temp_arena, entries, i);
        }
    }

    size_t entry_count = DYNAMIC_ARRAY_COUNT(entries);
    if (entry_count == 0) {
        LOG_WARN("VEHICLE - SPAWN | NO ENTRIES AVAILABLE");
        return;
    }

    int16_t vehicle_id = manager->next_vehicle_id++;

    uint16_t entry_index;
    if (entry_count == 1) {
        entry_index = 0;
    } else {
        entry_index = random_0_to_n((uint16_t)entry_count - 1);
    }
    EntryExitSlot* entry = &parking->entries[DYNAMIC_ARRAY_GET(entries, entry_index)];
    entry->slot.occupied_by = vehicle_id;

    Vehicle* vehicle = manager->free_head;
    if (vehicle == NULL) {
        vehicle = arena_alloc(manager->arena, sizeof(Vehicle));
    } else {
        manager->free_head = vehicle->next;
    }

    if (manager->active_head == NULL) {
        manager->active_head = vehicle;
        manager->active_tail = vehicle;
    } else {
        manager->active_tail->next = vehicle;
        manager->active_tail = vehicle;
    }

#ifdef DEBUG
    if (manager->manual_vehicle_control && manager->manual_vehicle == NULL) {
        manager->manual_vehicle = vehicle;
    }
#endif

    size_t model_count = DYNAMIC_ARRAY_COUNT(manager->models.models);
    if (model_count == 0) {
        EXIT_WITH_MESSAGE("No models available");
    }
    VehicleModel* model = &manager->models.models.items[random_0_to_n((uint16_t)model_count - 1)];
    vehicle->model = model;
    vehicle->state.kind = VEHICLE_STATE_ENTERING;
    vehicle->speed = 1;
    vehicle->id = vehicle_id;
    vehicle->color = (VehicleColor)random_0_to_n((uint16_t)VEHICLE_COLOR_COUNT - 1);
    vehicle->spawn_time = timestamp;
    vehicle->state.data.entering.entry = entry;
    vehicle->facing = entry->orientation;
    vehicle->front = parking_get_entry_slot_front(entry);
    vehicle->state.data.entering.frames_to_open_barrier = manager->state->frames_to_open_barrier;
    vehicle->next = NULL;

    LOG_INFO("VEHICLE - SPAWNED AT (START - (X %d, Y %d), END - (X %d, Y %d))",
             vehicle->front.start.x,
             vehicle->front.start.y,
             vehicle->front.end.x,
             vehicle->front.end.y);
    vehicle_set_road_occupancy(vehicle, temp_arena, parking->map, true);

    arena_clear(temp_arena);
}

void vehicle_manager_load_models(VehicleManager* manager) {
    vehicle_model_list_load(&manager->models, manager->arena, VEHICLE_MODEL_DIRECTORY);
}

void vehicle_manager_iterator_init(VehicleManagerIterator* iterator, VehicleManager* manager) {
    iterator->current = manager->active_head;
    iterator->prev = NULL;
}

void vehicle_manager_iterator_advance(VehicleManagerIterator* iterator) {
    iterator->prev = iterator->current;
    iterator->current = iterator->current->next;
}

bool vehicle_manager_iterator_has_next(VehicleManagerIterator* iterator) {
    return iterator->current != NULL;
}

static void vehicle_determine_leaving_exit(Vehicle* vehicle, Parking* parking) {
    if (parking->exit_count == 0) {
        EXIT_WITH_MESSAGE("No exits available");
    }

    uint16_t random_turn = random_0_to_n(parking->exit_count - 1);
    vehicle->state.data.leaving.moving_to_exit = &parking->exits[random_turn];
    vehicle->state.data.leaving.exit_line =
      parking_get_exit_slot_enter_line(vehicle->state.data.leaving.moving_to_exit);
    vehicle->state.data.leaving.exit_line_same_line = false;
    DYNAMIC_ARRAY_INIT(vehicle->state.data.leaving.random_turned_lines);
}

static void vehicle_determine_searched_parking_slot(Vehicle* vehicle, Parking* parking) {
    ParkingSlot* parking_slot = NULL;
    while (parking_slot == NULL) {
        uint16_t parking_slot_index = random_0_to_n((uint16_t)(parking->parking_slot_count - 1));
        LOG_DEBUG("VEHICLE %d | SELECTED PARKING SLOT INDEX %d", vehicle->id, parking_slot_index);
        parking_slot = &parking->parking_slots[parking_slot_index];
        if (parking_slot->slot.occupied_by != SLOT_UNOCCUPIED) {
            parking_slot = NULL;
        }
    }
    vehicle->state.data.searching.parking_slot = parking_slot;

    // Determine the line from where the vehicle can enter the parking slot
    PositionLine line_entered = parking_get_parking_slot_enter_line(parking_slot);
    Cell* adjacent_road;
    switch (parking_slot->orientation) {
        case CARDINAL_DIRECTION_NORTH:
            adjacent_road = &parking->map.cells[line_entered.start.x + 1][line_entered.start.y];
            break;
        case CARDINAL_DIRECTION_SOUTH:
            adjacent_road = &parking->map.cells[line_entered.start.x - 1][line_entered.start.y];
            break;
        case CARDINAL_DIRECTION_EAST:
            adjacent_road = &parking->map.cells[line_entered.start.x][line_entered.start.y - 1];
            break;
        case CARDINAL_DIRECTION_WEST:
            adjacent_road = &parking->map.cells[line_entered.start.x][line_entered.start.y + 1];
            break;
        default:
            EXIT_WITH_MESSAGE("Invalid orientation");
            break;
    }
    if (adjacent_road->type != ROAD) {
        EXIT_WITH_MESSAGE("Invalid adjacent road");
    }

    LOG_DEBUG("PARKING SLOT ORIENTATION %d | ADJACENT ROAD DIRECTION %d",
              parking_slot->orientation,
              adjacent_road->data.road.direction);
    VehicleSize vehicle_size = VEHICLE_SIZE;

    switch (parking_slot->orientation) {
        case CARDINAL_DIRECTION_NORTH:
            if (adjacent_road->data.road.direction == WEST) {
                vehicle->state.data.searching.parking_slot_enter_line.start = (Position){
                    .x = line_entered.start.x + vehicle_size.horizontal_size.height,
                    .y = line_entered.start.y,
                };
                vehicle->state.data.searching.parking_slot_enter_line.end = (Position){
                    .x = line_entered.start.x + 1,
                    .y = line_entered.start.y,
                };
                vehicle->state.data.searching.parking_slot_enter_steer_direction = STEER_RIGHT;
            } else if (adjacent_road->data.road.direction == EAST) {
                vehicle->state.data.searching.parking_slot_enter_line.start = (Position){
                    .x = line_entered.start.x + vehicle_size.horizontal_size.height,
                    .y = line_entered.start.y,
                };
                vehicle->state.data.searching.parking_slot_enter_line.end = (Position){
                    .x = line_entered.start.x + 1,
                    .y = line_entered.start.y,
                };
                vehicle->state.data.searching.parking_slot_enter_steer_direction = STEER_LEFT;
            } else {
                EXIT_WITH_MESSAGE("Invalid adjacent road direction %d",
                                  adjacent_road->data.road.direction);
            }
            break;
        case CARDINAL_DIRECTION_SOUTH:
            if (adjacent_road->data.road.direction == WEST) {
                vehicle->state.data.searching.parking_slot_enter_line.start = (Position){
                    .x = line_entered.end.x - 1,
                    .y = line_entered.end.y + vehicle_size.horizontal_size.height - 1,
                };
                vehicle->state.data.searching.parking_slot_enter_line.end = (Position){
                    .x = line_entered.end.x - vehicle_size.horizontal_size.height,
                    .y = line_entered.end.y + vehicle_size.horizontal_size.height - 1,
                };
                vehicle->state.data.searching.parking_slot_enter_steer_direction = STEER_LEFT;
            } else if (adjacent_road->data.road.direction == EAST) {
                vehicle->state.data.searching.parking_slot_enter_line.start = (Position){
                    .x = line_entered.end.x - vehicle_size.horizontal_size.height,
                    .y = line_entered.end.y + vehicle_size.horizontal_size.height,
                };
                vehicle->state.data.searching.parking_slot_enter_line.end = (Position){
                    .x = line_entered.end.x - 1,
                    .y = line_entered.end.y + vehicle_size.horizontal_size.height,
                };
                vehicle->state.data.searching.parking_slot_enter_steer_direction = STEER_RIGHT;
            } else {
                EXIT_WITH_MESSAGE("Invalid adjacent road direction %d",
                                  adjacent_road->data.road.direction);
            }
            break;
        case CARDINAL_DIRECTION_EAST:
            if (adjacent_road->data.road.direction == NORTH) {
                vehicle->state.data.searching.parking_slot_enter_line.start = (Position){
                    .x = line_entered.end.x,
                    .y = line_entered.end.y - vehicle_size.vertical_size.width,
                };
                vehicle->state.data.searching.parking_slot_enter_line.end = (Position){
                    .x = line_entered.end.x,
                    .y = line_entered.end.y - 1,
                };
                vehicle->state.data.searching.parking_slot_enter_steer_direction = STEER_RIGHT;
            } else if (adjacent_road->data.road.direction == SOUTH) {
                vehicle->state.data.searching.parking_slot_enter_line.start = (Position){
                    .x = line_entered.start.x,
                    .y = line_entered.start.y - vehicle_size.vertical_size.width,
                };
                vehicle->state.data.searching.parking_slot_enter_line.end = (Position){
                    .x = line_entered.start.x,
                    .y = line_entered.start.y - 1,
                };
                vehicle->state.data.searching.parking_slot_enter_steer_direction = STEER_LEFT;
            } else {
                EXIT_WITH_MESSAGE("Invalid adjacent road direction %d",
                                  adjacent_road->data.road.direction);
            }
            break;
        case CARDINAL_DIRECTION_WEST:
            if (adjacent_road->data.road.direction == NORTH) {
                vehicle->state.data.searching.parking_slot_enter_line.start = (Position){
                    .x = line_entered.end.x,
                    .y = line_entered.end.y + vehicle_size.vertical_size.width,
                };
                vehicle->state.data.searching.parking_slot_enter_line.end = (Position){
                    .x = line_entered.end.x,
                    .y = line_entered.end.y + 1,
                };
                vehicle->state.data.searching.parking_slot_enter_steer_direction = STEER_LEFT;
            } else if (adjacent_road->data.road.direction == SOUTH) {
                vehicle->state.data.searching.parking_slot_enter_line.start = (Position){
                    .x = line_entered.start.x,
                    .y = line_entered.start.y + vehicle_size.vertical_size.width,
                };
                vehicle->state.data.searching.parking_slot_enter_line.end = (Position){
                    .x = line_entered.start.x,
                    .y = line_entered.start.y + 1,
                };
                vehicle->state.data.searching.parking_slot_enter_steer_direction = STEER_RIGHT;
            } else {
                EXIT_WITH_MESSAGE("Invalid adjacent road direction %d",
                                  adjacent_road->data.road.direction);
            }
            break;
        default:
            EXIT_WITH_MESSAGE("Invalid orientation");
            break;
    }

    vehicle->state.data.searching.parking_slot_enter_line_reached = false;
    vehicle->state.data.searching.parking_slot_enter_line_same_line = false;
    DYNAMIC_ARRAY_INIT(vehicle->state.data.searching.random_turned_lines);
}

static bool vehicle_random_move(Vehicle* vehicle,
                                Parking* parking,
                                Arena* arena,
                                MoveWithResult moves[STEER_DIRECTION_COUNT]) {
    MoveWithResult valid_moves[STEER_DIRECTION_COUNT];
    uint8_t valid_move_count = 0;
    bool can_move_forward = false;

    for (uint8_t i = 0; i < STEER_DIRECTION_COUNT; i++) {
        MoveWithResult move = moves[i];
        if (move.result.kind == VEHICLE_MOVEMENT_RESULT_SUCCESS) {
            // Skip moves into parking slots (they haven't been selected)
            if (move.result.data.success.new_front_cell_type == PARKING_SLOT) {
                continue;
            }

            valid_moves[valid_move_count++] = move;

            if (move.move.steer_dir == STEER_STRAIGHT) {
                can_move_forward = true;
            }
        }
    }

    // No valid moves available
    if (valid_move_count == 0) {
        return false;
    }

    // Only one possibility => choose that one
    if (valid_move_count == 1) {
        vehicle_move(vehicle, &parking->map, valid_moves[0].move);
        return true;
    }

    // More than one possibility => check forward move probability first
    if (can_move_forward) {
        double base_move_forward_probability = 0.6;
        double random_value = random_0_to_1();
        if (random_value < base_move_forward_probability) {
            vehicle_move(vehicle,
                         &parking->map,
                         (Move){ .drive_dir = DRIVE_FORWARD, .steer_dir = STEER_STRAIGHT });
            return true;
        }
    }

    // Get the array to track already-tried moves (if applicable)
    PositionLineArray* random_turned_lines = NULL;
    switch (vehicle->state.kind) {
        case VEHICLE_STATE_SEARCHING:
            random_turned_lines = &vehicle->state.data.searching.random_turned_lines;
            break;
        case VEHICLE_STATE_LEAVING:
            random_turned_lines = &vehicle->state.data.leaving.random_turned_lines;
            break;
        case VEHICLE_STATE_ENTERING:
        case VEHICLE_STATE_PARKED:
        case VEHICLE_STATE_EXITING:
        case VEHICLE_STATE_EXITED:
            random_turned_lines = NULL;
            break;
    }

    // Filter out moves we've already tried (if tracking is enabled)
    MoveWithResult non_tried_moves[STEER_DIRECTION_COUNT];
    uint8_t non_tried_move_count = 0;

    if (random_turned_lines != NULL) {
        for (uint8_t i = 0; i < valid_move_count; i++) {
            if (!DYNAMIC_ARRAY_CONTAINS(*random_turned_lines,
                                        valid_moves[i].result.data.success.new_front,
                                        is_position_line_equal)) {
                non_tried_moves[non_tried_move_count++] = valid_moves[i];
            }
        }
    }

    // Choose from non-tried moves if available, otherwise from all valid moves
    MoveWithResult* moves_to_choose_from;
    uint8_t move_count;
    if (non_tried_move_count > 0) {
        moves_to_choose_from = non_tried_moves;
        move_count = non_tried_move_count;
    } else {
        moves_to_choose_from = valid_moves;
        move_count = valid_move_count;
    }

    uint16_t random_index = random_0_to_n(move_count - 1);
    MoveWithResult chosen_move = moves_to_choose_from[random_index];
    vehicle_move(vehicle, &parking->map, chosen_move.move);

    // Track the chosen move if we're tracking and there are multiple valid moves
    if (random_turned_lines != NULL && valid_move_count > 1) {
        DYNAMIC_ARRAY_PUSH(arena, *random_turned_lines, chosen_move.result.data.success.new_front);
    }

    return true;
}

static void vehicle_parking_spot_pathfinding(Vehicle* vehicle, Parking* parking, Arena* arena) {
    MoveWithResult move_results[STEER_DIRECTION_COUNT];
    vehicle_collect_moves(vehicle, parking, move_results);

    // If we have reached the line from where the vehicle can enter the parking slot, advance
    if (vehicle->state.data.searching.parking_slot_enter_line_reached) {
        LOG_DEBUG("VEHICLE - PATHFINDING | ENTER LINE REACHED, ADVANCING");
        Move advance_move = (Move){ .drive_dir = DRIVE_FORWARD, .steer_dir = STEER_STRAIGHT };
        if (vehicle_check_move(vehicle, &parking->map, advance_move).kind ==
            VEHICLE_MOVEMENT_RESULT_SUCCESS) {
            vehicle_move(vehicle, &parking->map, advance_move);
        }
        return;
    }

    // If we have reached the same line from where the vehicle can enter the parking slot turn to it
    if (is_position_line_equal(vehicle->front,
                               vehicle->state.data.searching.parking_slot_enter_line)) {
        SteeringDirection steer_direction =
          vehicle->state.data.searching.parking_slot_enter_steer_direction;
        Move turn_move = (Move){ .drive_dir = DRIVE_FORWARD, .steer_dir = steer_direction };
        if (vehicle_check_move(vehicle, &parking->map, turn_move).kind ==
            VEHICLE_MOVEMENT_RESULT_SUCCESS) {
            vehicle_move(vehicle, &parking->map, turn_move);
            vehicle->state.data.searching.parking_slot_enter_line_reached = true;
        }
        return;
    }

    // If we have reached the same line from where the vehicle can enter the parking slot, advance
    if (vehicle->state.data.searching.parking_slot_enter_line_same_line) {
        if (move_results[STEER_STRAIGHT].result.kind == VEHICLE_MOVEMENT_RESULT_SUCCESS) {
            LOG_DEBUG("VEHICLE - PATHFINDING | SAME LINE, ADVANCING");
            vehicle_move(vehicle, &parking->map, move_results[STEER_STRAIGHT].move);
            return;
        }
    }

    // Check for each exit that if we move forward, we enter it
    for (int i = 0; i < parking->exit_count; i++) {
        EntryExitSlot* exit = &parking->exits[i];
        PositionLine exit_line = parking_get_exit_slot_enter_line(exit);
        MoveWithResult move = move_results[STEER_STRAIGHT];
        LOG_INFO("VEHICLE - PATHFINDING | EXIT %d | MOVE %d", i, move.result.kind);
        if (move.result.kind == VEHICLE_MOVEMENT_RESULT_SUCCESS &&
            is_position_line_equal(move.result.data.success.new_front, exit_line)) {
            LOG_DEBUG("VEHICLE - PATHFINDING | DETECTED EXIT ON SAME AXIS, SHOULD TAKE NEXT TURN");
            if (move_results[STEER_LEFT].result.kind == VEHICLE_MOVEMENT_RESULT_SUCCESS) {
                vehicle_move(vehicle, &parking->map, move_results[STEER_LEFT].move);
            } else if (move_results[STEER_RIGHT].result.kind == VEHICLE_MOVEMENT_RESULT_SUCCESS) {
                vehicle_move(vehicle, &parking->map, move_results[STEER_RIGHT].move);
            }
            return;
        }
    }

    for (int i = 0; i < STEER_DIRECTION_COUNT; i++) {
        MoveWithResult move = move_results[i];
        if (move.result.kind == VEHICLE_MOVEMENT_RESULT_SUCCESS) {
            if (is_position_line_same_axis(move.result.data.success.new_front,
                                           vehicle->state.data.searching.parking_slot_enter_line,
                                           move.result.data.success.new_facing)) {
                LOG_DEBUG("VEHICLE - PATHFINDING | ADVANCING TO SAME AXIS");
                vehicle_move(vehicle, &parking->map, move.move);
                vehicle->state.data.searching.parking_slot_enter_line_same_line = true;
                return;
            }
        }
    }

    if (!vehicle_random_move(vehicle, parking, arena, move_results)) {
        if (move_results[STEER_STRAIGHT].result.kind == VEHICLE_MOVEMENT_RESULT_BLOCKED) {
            Move reverse_move = (Move){ .drive_dir = DRIVE_REVERSE, .steer_dir = STEER_STRAIGHT };
            if (vehicle_check_move(vehicle, &parking->map, reverse_move).kind ==
                VEHICLE_MOVEMENT_RESULT_SUCCESS) {
                vehicle_move(vehicle, &parking->map, reverse_move);
            }
        }
    }
}

static void vehicle_exit_pathfinding(Vehicle* vehicle, Parking* parking, Arena* arena) {
    MoveWithResult move_results[STEER_DIRECTION_COUNT];
    vehicle_collect_moves(vehicle, parking, move_results);

    // If we have reached the line from where the vehicle can enter the exit, advance
    if (vehicle->state.data.leaving.exit_line_same_line) {
        LOG_DEBUG("VEHICLE - PATHFINDING | EXIT LINE REACHED, ADVANCING");
        if (move_results[STEER_STRAIGHT].result.kind == VEHICLE_MOVEMENT_RESULT_SUCCESS) {
            vehicle_move(vehicle, &parking->map, move_results[STEER_STRAIGHT].move);
            return;
        }
        return;
    }

    if (is_position_line_equal(vehicle->front, vehicle->state.data.leaving.exit_line)) {
        if (move_results[STEER_STRAIGHT].result.kind == VEHICLE_MOVEMENT_RESULT_SUCCESS) {
            vehicle_move(vehicle, &parking->map, move_results[STEER_STRAIGHT].move);
            return;
        }
    }

    for (int i = 0; i < STEER_DIRECTION_COUNT; i++) {
        MoveWithResult move = move_results[i];
        if (move.result.kind == VEHICLE_MOVEMENT_RESULT_SUCCESS) {
            if (is_position_line_same_axis(move.result.data.success.new_front,
                                           vehicle->state.data.leaving.exit_line,
                                           move.result.data.success.new_facing)) {
                LOG_DEBUG("VEHICLE - PATHFINDING | ADVANCING TO SAME AXIS");
                vehicle_move(vehicle, &parking->map, move.move);
                vehicle->state.data.leaving.exit_line_same_line = true;
                return;
            }
        }
    }

    if (!vehicle_random_move(vehicle, parking, arena, move_results)) {
        if (move_results[STEER_STRAIGHT].result.kind == VEHICLE_MOVEMENT_RESULT_BLOCKED) {
            Move reverse_move = (Move){ .drive_dir = DRIVE_REVERSE, .steer_dir = STEER_STRAIGHT };
            if (vehicle_check_move(vehicle, &parking->map, reverse_move).kind ==
                VEHICLE_MOVEMENT_RESULT_SUCCESS) {
                vehicle_move(vehicle, &parking->map, reverse_move);
            }
        }
    }
}

static void vehicle_tick_move(Vehicle* vehicle, Parking* parking, Arena* arena) {

    switch (vehicle->state.kind) {
        case VEHICLE_STATE_ENTERING:;
            // When entering, advance until we reach a road or we cannot advance anymore
            switch (
              vehicle_check_move(vehicle,
                                 &parking->map,
                                 (Move){ .drive_dir = DRIVE_FORWARD, .steer_dir = STEER_STRAIGHT })
                .kind) {
                case VEHICLE_MOVEMENT_RESULT_SUCCESS:
                    vehicle_move(vehicle,
                                 &parking->map,
                                 (Move){ .drive_dir = DRIVE_FORWARD, .steer_dir = STEER_STRAIGHT });
                    break;
                case VEHICLE_MOVEMENT_RESULT_CANNOT_MOVE:
                    // Try to turn
                    if (vehicle_check_move(
                          vehicle,
                          &parking->map,
                          (Move){ .drive_dir = DRIVE_FORWARD, .steer_dir = STEER_LEFT })
                          .kind == VEHICLE_MOVEMENT_RESULT_SUCCESS) {
                        vehicle_move(vehicle,
                                     &parking->map,
                                     (Move){ .drive_dir = DRIVE_FORWARD, .steer_dir = STEER_LEFT });
                    } else if (vehicle_check_move(
                                 vehicle,
                                 &parking->map,
                                 (Move){ .drive_dir = DRIVE_FORWARD, .steer_dir = STEER_RIGHT })
                                 .kind == VEHICLE_MOVEMENT_RESULT_SUCCESS) {
                        vehicle_move(
                          vehicle,
                          &parking->map,
                          (Move){ .drive_dir = DRIVE_FORWARD, .steer_dir = STEER_RIGHT });
                    } else {
                        LOG_WARN("VEHICLE | IN ENTRANCE | BLOCKED");
                        break;
                    }
                    break;
                case VEHICLE_MOVEMENT_RESULT_INVALID_POSITION:
                case VEHICLE_MOVEMENT_RESULT_BLOCKED:
                    break;
            }
            break;
        case VEHICLE_STATE_SEARCHING:;
            if (vehicle->state.data.searching.parking_slot == NULL) {
                vehicle_determine_searched_parking_slot(vehicle, parking);
            } else if (vehicle->state.data.searching.parking_slot->slot.occupied_by !=
                         SLOT_UNOCCUPIED &&
                       vehicle->state.data.searching.parking_slot->slot.occupied_by !=
                         vehicle->id) {
                // The parking slot is occupied by another vehicle, we need to find a new one
                vehicle_determine_searched_parking_slot(vehicle, parking);
            }

            vehicle_parking_spot_pathfinding(vehicle, parking, arena);
            break;
        case VEHICLE_STATE_PARKED:
            switch (vehicle->state.data.parked.parked_status) {
                case VEHICLE_PARKED_IDLING:
                    uint16_t random_leave = random_0_to_n(100);
                    if (random_leave == 0) {
                        LOG_DEBUG("VEHICLE - PARKED | %d | LEAVING SLOT", vehicle->id);
                        vehicle->state.data.parked.parked_status = VEHICLE_PARKED_REVERSING;
                    }
                    break;
                case VEHICLE_PARKED_REVERSING:
                    VehicleMovementResult reverse_move_result = vehicle_check_move(
                      vehicle,
                      &parking->map,
                      (Move){ .drive_dir = DRIVE_REVERSE, .steer_dir = STEER_STRAIGHT });
                    LOG_DEBUG("VEHICLE - PARKED | %d | TRYING TO REVERSE", vehicle->id);
                    if (reverse_move_result.kind == VEHICLE_MOVEMENT_RESULT_SUCCESS) {
                        vehicle_move(
                          vehicle,
                          &parking->map,
                          (Move){ .drive_dir = DRIVE_REVERSE, .steer_dir = STEER_STRAIGHT });
                    } else if (reverse_move_result.kind == VEHICLE_MOVEMENT_RESULT_CANNOT_MOVE) {
                        LOG_DEBUG("VEHICLE - PARKED | %d | CANNOT MOVE, TURNING INTO ROAD",
                                  vehicle->id);
                        vehicle->state.data.parked.parked_status = VEHICLE_PARKED_TURNING_INTO_ROAD;
                    }
                    break;
                case VEHICLE_PARKED_TURNING_INTO_ROAD:
                    Move parked_turn_move =
                      (Move){ .drive_dir = DRIVE_REVERSE,
                              .steer_dir = vehicle->state.data.parked.parking_steer_direction };
                    VehicleMovementResult turn_move_result =
                      vehicle_check_move(vehicle, &parking->map, parked_turn_move);
                    if (turn_move_result.kind == VEHICLE_MOVEMENT_RESULT_SUCCESS) {
                        LOG_DEBUG(
                          "VEHICLE - PARKED | %d | TURNING INTO ROAD SUCCESS, MOVING FORWARD",
                          vehicle->id);
                        vehicle_move(vehicle, &parking->map, parked_turn_move);
                    } else {
                        LOG_DEBUG(
                          "VEHICLE - PARKED | %d | TURNING INTO ROAD BLOCKED, GOING BACK IN",
                          vehicle->id);
                        vehicle->state.data.parked.parked_status = VEHICLE_PARKED_GOING_BACK_IN;
                    }
                    break;
                case VEHICLE_PARKED_GOING_BACK_IN:
                    PositionLine parking_slot_enter_line =
                      parking_get_parking_slot_front(vehicle->state.data.parked.parking_slot);
                    if (is_position_line_equal(vehicle->front, parking_slot_enter_line)) {
                        LOG_DEBUG("VEHICLE | %d | REACHED PARKING SLOT ENTER LINE, REVERSING",
                                  vehicle->id);
                        vehicle->state.data.parked.parked_status = VEHICLE_PARKED_REVERSING;
                    } else {
                        Move into_slot_move =
                          (Move){ .drive_dir = DRIVE_FORWARD, .steer_dir = STEER_STRAIGHT };
                        if (vehicle_check_move(vehicle, &parking->map, into_slot_move).kind ==
                            VEHICLE_MOVEMENT_RESULT_SUCCESS) {
                            vehicle_move(vehicle, &parking->map, into_slot_move);
                        }
                    }
                    break;
            }
            break;
        case VEHICLE_STATE_LEAVING:
            if (vehicle->state.data.leaving.moving_to_exit == NULL) {
                vehicle_determine_leaving_exit(vehicle, parking);
            }

            vehicle_exit_pathfinding(vehicle, parking, arena);
            break;
        case VEHICLE_STATE_EXITING:
            // If it cannot advance, we just remove it, probably means that it is out of the
            // parking
            if (vehicle_check_move(
                  vehicle,
                  &parking->map,
                  (Move){ .drive_dir = DRIVE_FORWARD, .steer_dir = STEER_STRAIGHT })
                  .kind == VEHICLE_MOVEMENT_RESULT_SUCCESS) {
                vehicle_move(vehicle,
                             &parking->map,
                             (Move){ .drive_dir = DRIVE_FORWARD, .steer_dir = STEER_STRAIGHT });
            }
            break;
        case VEHICLE_STATE_EXITED:
            EXIT_WITH_MESSAGE("VEHICLE | TICK | VEHICLE HAS ALREADY EXITED");
            break;
        default:
            EXIT_WITH_MESSAGE("VEHICLE | TICK | UNKNOWN STATE %d", vehicle->state.kind);
            break;
    }
}

static VehicleStateKind vehicle_manager_tick_vehicle_check_transition(VehicleManager* manager,
                                                                      Vehicle* vehicle,
                                                                      Parking* parking) {
    switch (vehicle->state.kind) {
        case VEHICLE_STATE_ENTERING:
            if (vehicle->state.data.entering.frames_to_open_barrier > 0) {
                vehicle->state.data.entering.frames_to_open_barrier--;
            } else {
                vehicle->state.data.entering.entry->barrier_state = BARRIER_STATE_OPEN;
            }

            // Check if out of entrance
            if (is_vehicle_out_of_entrance(vehicle, vehicle->state.data.entering.entry)) {
                vehicle->state.data.entering.entry->barrier_state = BARRIER_STATE_CLOSED;
                vehicle->state.data.entering.entry->slot.occupied_by = SLOT_UNOCCUPIED;
                vehicle->state.kind = VEHICLE_STATE_SEARCHING;
                vehicle->state.data.searching.parking_slot = NULL;
            }
            break;
        case VEHICLE_STATE_SEARCHING:
            int16_t parking_spot_index = get_vehicle_in_parking_spot(vehicle, parking);
            SteeringDirection parking_steer_direction =
              vehicle->state.data.searching.parking_slot_enter_steer_direction == STEER_LEFT
                ? STEER_RIGHT
                : STEER_LEFT;
            if (parking_spot_index != -1) {
                vehicle->state.kind = VEHICLE_STATE_PARKED;
                vehicle->state.data.parked.parking_slot =
                  &parking->parking_slots[parking_spot_index];
                vehicle->state.data.parked.parking_slot->slot.occupied_by = vehicle->id;
                vehicle->state.data.parked.parking_steer_direction = parking_steer_direction;
                vehicle->state.data.parked.parked_status = VEHICLE_PARKED_IDLING;
            } else {
                int16_t exit_index = get_vehicle_in_exit(vehicle, parking);
                if (exit_index != -1) {
                    LOG_ERROR("VEHICLE - TICK | EXIT %d | OCCUPIED", exit_index);
                    vehicle->state.kind = VEHICLE_STATE_EXITING;
                    vehicle->state.data.exiting.exit = &parking->exits[exit_index];
                    vehicle->state.data.exiting.exit->slot.occupied_by = vehicle->id;
                }
            }

            break;
        case VEHICLE_STATE_PARKED:
            if (is_vehicle_out_of_parking_slot(
                  vehicle, parking, vehicle->state.data.parked.parking_slot)) {
                vehicle->state.data.parked.parking_slot->slot.occupied_by = SLOT_UNOCCUPIED;
                vehicle->state.kind = VEHICLE_STATE_LEAVING;
                vehicle->state.data.leaving.moving_to_exit = NULL;
                vehicle->state.data.leaving.exit_line_same_line = false;
            }
            break;
        case VEHICLE_STATE_LEAVING:
            int16_t exit_index = get_vehicle_in_exit(vehicle, parking);
            if (exit_index != -1) {
                vehicle->state.kind = VEHICLE_STATE_EXITING;
                vehicle->state.data.exiting.exit = &parking->exits[exit_index];
                vehicle->state.data.exiting.exit->slot.occupied_by = vehicle->id;
            }
            break;
        case VEHICLE_STATE_EXITING:
            if (vehicle_check_move(
                  vehicle,
                  &parking->map,
                  (Move){ .drive_dir = DRIVE_FORWARD, .steer_dir = STEER_STRAIGHT })
                  .kind != VEHICLE_MOVEMENT_RESULT_SUCCESS) {
                if (vehicle->state.data.exiting.exit->barrier_state == BARRIER_STATE_OPEN) {
                    vehicle->state.data.exiting.exit->barrier_state = BARRIER_STATE_CLOSED;
                    vehicle->state.data.exiting.exit->slot.occupied_by = SLOT_UNOCCUPIED;
                    vehicle->state.kind = VEHICLE_STATE_EXITED;
                } else if (vehicle->state.data.exiting.is_in_front_of_barrier) {
                    if (vehicle->state.data.exiting.frames_to_open_barrier > 0) {
                        vehicle->state.data.exiting.frames_to_open_barrier--;
                    } else {
                        vehicle->state.data.exiting.exit->barrier_state = BARRIER_STATE_OPEN;
                    }
                } else {
                    vehicle->state.data.exiting.is_in_front_of_barrier = true;
                    vehicle->state.data.exiting.frames_to_open_barrier =
                      manager->state->frames_to_open_barrier;
                }
            }
            break;
        case VEHICLE_STATE_EXITED:
            EXIT_WITH_MESSAGE("VEHICLE | TICK | VEHICLE HAS ALREADY EXITED");
            break;
        default:
            EXIT_WITH_MESSAGE("VEHICLE | TICK | UNKNOWN STATE %d", vehicle->state.kind);
            break;
    }

    return vehicle->state.kind;
}

VehicleStateKind vehicle_manager_tick_vehicle(VehicleManager* manager,
                                              VehicleManagerIterator* iterator,
                                              Parking* parking) {
    Vehicle* current = iterator->current;
    Vehicle* prev = iterator->prev;

#ifdef DEBUG
    if (!manager->manual_vehicle_control) {
#endif
        Arena* arena = manager->arena;
        vehicle_tick_move(current, parking, arena);
#ifdef DEBUG
    }
#endif
    VehicleStateKind current_state = current->state.kind;
    VehicleStateKind new_state =
      vehicle_manager_tick_vehicle_check_transition(manager, current, parking);
    if (new_state != current_state) {
        switch (new_state) {
            case VEHICLE_STATE_PARKED:
                LOG_INFO("VEHICLE - PARKED | COUNT %d", parking->parked_vehicle_count);
                parking->parked_vehicle_count++;
                break;
            case VEHICLE_STATE_LEAVING:
                LOG_INFO("VEHICLE - LEAVING | COUNT %d", parking->parked_vehicle_count);
                parking->parked_vehicle_count--;
                break;
            case VEHICLE_STATE_ENTERING:
                LOG_INFO("VEHICLE - ENTERING | COUNT %d", parking->parked_vehicle_count);
                break;
            case VEHICLE_STATE_SEARCHING:
                LOG_INFO("VEHICLE - SEARCHING | COUNT %d", parking->parked_vehicle_count);
                break;
            case VEHICLE_STATE_EXITING:
                LOG_INFO("VEHICLE - EXITING | COUNT %d", parking->parked_vehicle_count);
                break;
            case VEHICLE_STATE_EXITED:
#ifdef DEBUG
                if (manager->manual_vehicle_control) {
                    manager->manual_vehicle = NULL;
                }
#endif
                break;
        }
    }

    if (new_state == VEHICLE_STATE_EXITED) {
        iterator->current = current->next;
        if (prev == NULL) {
            iterator->prev = NULL;
        }

        if (prev == NULL) {
            manager->active_head = current->next;
        } else {
            prev->next = current->next;
        }

        if (current == manager->active_tail) {
            manager->active_tail = prev;
        }

        current->next = manager->free_head;
        manager->free_head = current;
    }

    return new_state;
}

static void vehicle_collect_moves(Vehicle* vehicle,
                                  Parking* parking,
                                  MoveWithResult moves[STEER_DIRECTION_COUNT]) {
    VehicleMovementResult move_result;
    for (int i = 0; i < STEER_DIRECTION_COUNT; i++) {
        move_result = vehicle_check_move(
          vehicle,
          &parking->map,
          (Move){ .drive_dir = DRIVE_FORWARD, .steer_dir = (SteeringDirection)i });
        moves[i] = (MoveWithResult){ .move = (Move){ .drive_dir = DRIVE_FORWARD,
                                                     .steer_dir = (SteeringDirection)i },
                                     .result = move_result };
    }
}

static bool is_vehicle_out_of_entrance(Vehicle* vehicle, EntryExitSlot* entrance) {
    PositionLine rear = vehicle_get_rear_line(vehicle->facing, vehicle->front);
    Position entrance_barrier = entrance->barrier_positions[0];
    switch (entrance->orientation) {
        case CARDINAL_DIRECTION_NORTH:
        case CARDINAL_DIRECTION_SOUTH:
            return rear.start.x > entrance_barrier.x;
        case CARDINAL_DIRECTION_EAST:
        case CARDINAL_DIRECTION_WEST:
            return rear.start.y < entrance_barrier.y;
    }
}

static bool is_position_line_equal(PositionLine line1, PositionLine line2) {
    return (line1.start.x == line2.start.x && line1.start.y == line2.start.y &&
            line1.end.x == line2.end.x && line1.end.y == line2.end.y) ||
           (line1.start.x == line2.end.x && line1.start.y == line2.end.y &&
            line1.end.x == line2.start.x && line1.end.y == line2.start.y);
}

static bool is_vehicle_out_of_parking_slot(Vehicle* vehicle, Parking* parking, ParkingSlot* slot) {
    PositionLine slot_front = parking_get_parking_slot_enter_line(slot);

    Arena* temp_arena = scratch_arena_get();
    bool is_in_position_line =
      vehicle_is_in_position_line(vehicle, slot_front, &parking->map, temp_arena);
    arena_clear(temp_arena);

    return !is_in_position_line;
}

static int16_t get_vehicle_in_parking_spot(Vehicle* vehicle, Parking* parking) {
    PositionLine front = vehicle->front;

    for (uint16_t i = 0; i < parking->parking_slot_count; i++) {
        ParkingSlot* slot = &parking->parking_slots[i];
        PositionLine slot_front = parking_get_parking_slot_front(slot);
        if (is_position_line_equal(front, slot_front)) {
            return (int16_t)i;
        }
    }
    return -1;
}

static int16_t get_vehicle_in_exit(Vehicle* vehicle, Parking* parking) {
    PositionLine front = vehicle->front;
    for (uint16_t i = 0; i < parking->exit_count; i++) {
        EntryExitSlot* slot = &parking->exits[i];
        PositionLine slot_front = parking_get_exit_slot_front(slot);
        if (is_position_line_equal(front, slot_front)) {
            return (int16_t)i;
        }
    }
    return -1;
}

#ifdef DEBUG
void vehicle_manager_toggle_manual_vehicle_control(VehicleManager* manager) {
    manager->manual_vehicle_control = !manager->manual_vehicle_control;
    if (manager->manual_vehicle_control) {
        manager->manual_vehicle = manager->active_head;
    } else {
        manager->manual_vehicle = NULL;
    }
}

void vehicle_manager_manual_next(VehicleManager* manager) {
    if (manager->manual_vehicle == NULL) {
        return;
    }
    manager->manual_vehicle = manager->manual_vehicle->next;
    if (manager->manual_vehicle == NULL) {
        manager->manual_vehicle = manager->active_head;
    }
}

void vehicle_manager_manual_move(VehicleManager* manager, Map* map, Move move) {
    if (manager->manual_vehicle == NULL) {
        return;
    }

    if (vehicle_check_move(manager->manual_vehicle, map, move).kind !=
        VEHICLE_MOVEMENT_RESULT_SUCCESS) {
        return;
    }

    vehicle_move(manager->manual_vehicle, map, move);
}

void vehicle_manager_toggle_reverse(VehicleManager* manager) {
    manager->reverse_manual_vehicle_control = !manager->reverse_manual_vehicle_control;
}

#endif

void vehicle_manager_cleanup(VehicleManager* manager) {
    manager->active_head = NULL;
    manager->active_tail = NULL;
    manager->free_head = NULL;
}

static bool is_position_line_same_axis(PositionLine line1,
                                       PositionLine line2,
                                       CardinalDirection facing) {
    // Check that either x or y is the same for both lines
    switch (facing) {
        case CARDINAL_DIRECTION_NORTH:
        case CARDINAL_DIRECTION_SOUTH:
            return line1.start.y == line2.start.y && line1.end.y == line2.end.y;
        case CARDINAL_DIRECTION_EAST:
        case CARDINAL_DIRECTION_WEST:
            return line1.start.x == line2.start.x && line1.end.x == line2.end.x;
    }

    EXIT_WITH_MESSAGE("Invalid cardinal direction %d", facing);
}
