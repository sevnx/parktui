#include "manager.h"
#include "core/game/vehicle/vehicle.h"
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

static const char* VEHICLE_MODEL_DIRECTORY = "resources/vehicles/cars";

static bool is_vehicle_out_of_entrance(Vehicle* vehicle, EntryExitSlot* exit);

/** Returns the index of the parking spot the vehicle is in, -1 if not in a parking spot */
static int16_t get_vehicle_in_parking_spot(Vehicle* vehicle, Parking* parking);

/** Returns the index of the exit the vehicle is in, -1 if not in an exit */
static int16_t get_vehicle_in_exit(Vehicle* vehicle, Parking* parking);

static bool is_position_line_equal(PositionLine line1, PositionLine line2);

static bool is_vehicle_out_of_parking_slot(Vehicle* vehicle, Parking* parking, ParkingSlot* slot);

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
    vehicle->movement_dir = MOVEMENT_FORWARD;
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
                vehicle->state.data.searching.parking_slot_enter_turn_direction = TURN_RIGHT;
            } else if (adjacent_road->data.road.direction == EAST) {
                vehicle->state.data.searching.parking_slot_enter_line.start = (Position){
                    .x = line_entered.start.x + vehicle_size.horizontal_size.height,
                    .y = line_entered.start.y,
                };
                vehicle->state.data.searching.parking_slot_enter_line.end = (Position){
                    .x = line_entered.start.x + 1,
                    .y = line_entered.start.y,
                };
                vehicle->state.data.searching.parking_slot_enter_turn_direction = TURN_LEFT;
            } else {
                EXIT_WITH_MESSAGE("Invalid adjacent road direction %d",
                                  adjacent_road->data.road.direction);
            }
            break;
        case CARDINAL_DIRECTION_SOUTH:
            if (adjacent_road->data.road.direction == WEST) {
                vehicle->state.data.searching.parking_slot_enter_line.start = (Position){
                    .x = line_entered.end.x - 1,
                    .y = line_entered.end.y,
                };
                vehicle->state.data.searching.parking_slot_enter_line.end = (Position){
                    .x = line_entered.end.x - vehicle_size.horizontal_size.height,
                    .y = line_entered.end.y,
                };
                vehicle->state.data.searching.parking_slot_enter_turn_direction = TURN_LEFT;
            } else if (adjacent_road->data.road.direction == EAST) {
                vehicle->state.data.searching.parking_slot_enter_line.start = (Position){
                    .x = line_entered.end.x - vehicle_size.horizontal_size.height,
                    .y = line_entered.end.y,
                };
                vehicle->state.data.searching.parking_slot_enter_line.end = (Position){
                    .x = line_entered.end.x - 1,
                    .y = line_entered.end.y,
                };
                vehicle->state.data.searching.parking_slot_enter_turn_direction = TURN_RIGHT;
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
                vehicle->state.data.searching.parking_slot_enter_turn_direction = TURN_RIGHT;
            } else if (adjacent_road->data.road.direction == SOUTH) {
                vehicle->state.data.searching.parking_slot_enter_line.start = (Position){
                    .x = line_entered.start.x,
                    .y = line_entered.start.y - vehicle_size.vertical_size.width,
                };
                vehicle->state.data.searching.parking_slot_enter_line.end = (Position){
                    .x = line_entered.start.x,
                    .y = line_entered.start.y - 1,
                };
                vehicle->state.data.searching.parking_slot_enter_turn_direction = TURN_LEFT;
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
                vehicle->state.data.searching.parking_slot_enter_turn_direction = TURN_RIGHT;
            } else if (adjacent_road->data.road.direction == SOUTH) {
                vehicle->state.data.searching.parking_slot_enter_line.start = (Position){
                    .x = line_entered.start.x,
                    .y = line_entered.start.y + vehicle_size.vertical_size.width,
                };
                vehicle->state.data.searching.parking_slot_enter_line.end = (Position){
                    .x = line_entered.start.x,
                    .y = line_entered.start.y + 1,
                };
                vehicle->state.data.searching.parking_slot_enter_turn_direction = TURN_LEFT;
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
}

static void vehicle_tick_move(Vehicle* vehicle, Parking* parking) {
    switch (vehicle->state.kind) {
        case VEHICLE_STATE_ENTERING:;
            // When entering, advance until we reach a road or we cannot advance anymore
            switch (vehicle_advance_check(vehicle, parking->map, MOVEMENT_FORWARD)) {
                case VEHICLE_MOVEMENT_RESULT_SUCCESS:
                    vehicle_advance(vehicle, parking->map, MOVEMENT_FORWARD);
                    break;
                case VEHICLE_MOVEMENT_RESULT_CANNOT_MOVE:
                    // Try to turn
                    if (vehicle_turn_check(vehicle, parking->map, TURN_LEFT) ==
                        VEHICLE_MOVEMENT_RESULT_SUCCESS) {
                        vehicle_turn(vehicle, parking->map, TURN_LEFT);
                    } else if (vehicle_turn_check(vehicle, parking->map, TURN_RIGHT) ==
                               VEHICLE_MOVEMENT_RESULT_SUCCESS) {
                        vehicle_turn(vehicle, parking->map, TURN_RIGHT);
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
            }

            if (vehicle->state.data.searching.parking_slot_enter_line_reached) {
                vehicle_advance(vehicle, &parking->map, MOVEMENT_FORWARD);
            } else if (is_position_line_equal(
                         vehicle->front, vehicle->state.data.searching.parking_slot_enter_line)) {
                vehicle_turn(vehicle,
                             &parking->map,
                             vehicle->state.data.searching.parking_slot_enter_turn_direction);
                vehicle->state.data.searching.parking_slot_enter_line_reached = true;
            }

            int random_move = random_0_to_n(10) - 1;
            if (random_move < 6) {
                if (vehicle_advance_check(vehicle, parking->map, MOVEMENT_FORWARD) ==
                    VEHICLE_MOVEMENT_RESULT_SUCCESS) {
                    vehicle_advance(vehicle, parking->map, MOVEMENT_FORWARD);
                }
            } else if (random_move < 8) {
                if (vehicle_turn_check(vehicle, parking->map, TURN_LEFT) ==
                    VEHICLE_MOVEMENT_RESULT_SUCCESS) {
                    vehicle_turn(vehicle, parking->map, TURN_LEFT);
                }
            } else {
                if (vehicle_turn_check(vehicle, parking->map, TURN_RIGHT) ==
                    VEHICLE_MOVEMENT_RESULT_SUCCESS) {
                    vehicle_turn(vehicle, parking->map, TURN_RIGHT);
                }
            }
            break;
        case VEHICLE_STATE_PARKED:
            if (!vehicle->state.data.parked.leaving_parking_slot) {
                uint16_t random_leave = random_0_to_n(50);
                if (random_leave == 0) {
                    vehicle->state.data.parked.leaving_parking_slot = true;
                }
            } else {
                // Go back then turn when we cannot advance anymore
                if (vehicle_advance_check(vehicle, &parking->map, MOVEMENT_REVERSE) ==
                    VEHICLE_MOVEMENT_RESULT_SUCCESS) {
                    vehicle_advance(vehicle, &parking->map, MOVEMENT_REVERSE);
                } else if (vehicle_turn_check(vehicle, &parking->map, TURN_LEFT) ==
                           VEHICLE_MOVEMENT_RESULT_SUCCESS) {
                    vehicle_turn(vehicle, &parking->map, TURN_LEFT);
                } else if (vehicle_turn_check(vehicle, &parking->map, TURN_RIGHT) ==
                           VEHICLE_MOVEMENT_RESULT_SUCCESS) {
                    vehicle_turn(vehicle, &parking->map, TURN_RIGHT);
                }
            }
        case VEHICLE_STATE_LEAVING:
            if (vehicle->state.data.leaving.moving_to_exit == NULL) {
                uint16_t random_turn = random_0_to_n(parking->exit_count - 1);
                vehicle->state.data.leaving.moving_to_exit = &parking->exits[random_turn];
                vehicle->state.data.leaving.exit_line =
                  parking_get_exit_slot_enter_line(vehicle->state.data.leaving.moving_to_exit);
            }
            break;
        case VEHICLE_STATE_EXITING:
            // If it cannot advance, we just remove it, probably means that it is out of the parking
            if (vehicle_advance_check(vehicle, parking->map, MOVEMENT_FORWARD) ==
                VEHICLE_MOVEMENT_RESULT_SUCCESS) {
                vehicle_advance(vehicle, parking->map, MOVEMENT_FORWARD);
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
            if (parking_spot_index != -1) {
                vehicle->state.kind = VEHICLE_STATE_PARKED;
                vehicle->state.data.parked.parking_slot =
                  &parking->parking_slots[parking_spot_index];
                vehicle->state.data.parked.parking_slot->slot.occupied_by = vehicle->id;
            } else {
                int16_t exit_index = get_vehicle_in_exit(vehicle, parking);
                if (exit_index != -1) {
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
            if (vehicle_advance_check(vehicle, parking->map, MOVEMENT_FORWARD) !=
                VEHICLE_MOVEMENT_RESULT_SUCCESS) {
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
        vehicle_tick_move(current, parking);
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

void vehicle_manager_manual_advance(VehicleManager* manager,
                                    Map* map,
                                    MovementDirection direction) {
    if (manager->manual_vehicle == NULL) {
        return;
    }

    if (vehicle_advance_check(manager->manual_vehicle, map, direction) !=
        VEHICLE_MOVEMENT_RESULT_SUCCESS) {
        return;
    }
    vehicle_advance(manager->manual_vehicle, map, direction);
}

void vehicle_manager_manual_turn(VehicleManager* manager, Map* map, TurnDirection direction) {
    if (manager->manual_vehicle == NULL) {
        return;
    }

    if (vehicle_turn_check(manager->manual_vehicle, map, direction) !=
        VEHICLE_MOVEMENT_RESULT_SUCCESS) {
        return;
    }
    vehicle_turn(manager->manual_vehicle, map, direction);
}
#endif

void vehicle_manager_cleanup(VehicleManager* manager) {
    manager->active_head = NULL;
    manager->active_tail = NULL;
    manager->free_head = NULL;
}
