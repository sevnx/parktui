#include "manager.h"
#include "core/game/vehicle/vehicle.h"
#include "core/map/direction.h"
#include "core/map/slot.h"
#include "core/utils/scratch_arena.h"
#include "lib/collection/dynamic_array.h"
#include "lib/coords/position.h"
#include "lib/logger/logger.h"
#include "lib/random/random.h"
#include <assert.h>
#include <dirent.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

static const char* VEHICLE_MODEL_DIRECTORY[VEHICLE_TYPE_COUNT] = {
    [VEHICLE_TYPE_CAR] = "resources/vehicles/cars",
};

static bool is_vehicle_out_of_entrance(Vehicle* vehicle, EntryExitSlot* exit);

/** Returns the index of the parking spot the vehicle is in, -1 if not in a parking spot */
static int16_t get_vehicle_in_parking_spot(Vehicle* vehicle, Parking* parking);

/** Returns the index of the exit the vehicle is in, -1 if not in an exit */
static int16_t get_vehicle_in_exit(Vehicle* vehicle, Parking* parking);

static bool is_position_line_equal(PositionLine line1, PositionLine line2);

static bool is_vehicle_in_parking_spot(Vehicle* vehicle, ParkingSlot* slot);

void vehicle_model_list_load(VehicleModelList* list,
                             Arena* arena,
                             VehicleType type,
                             const char* directory) {
    LOG_TRACE("VEHICLE - LOAD MODEL LIST | DIRECTORY %s", directory);
    DYNAMIC_ARRAY_INIT(list->models);
    list->type = type;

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
        if (vehicle_model_load(&model, arena, type, filepath) != 0) {
            LOG_WARN("VEHICLE - LOAD MODEL LIST | FAILED TO LOAD MODEL %s", filepath);
            continue;
        }
        DYNAMIC_ARRAY_PUSH(arena, list->models, model);
    }

    closedir(dir);
}

void vehicle_manager_init(VehicleManager* manager, Arena* arena) {
    manager->free_head = NULL;
    manager->active_head = NULL;
    manager->active_tail = NULL;
    manager->parked_vehicle_count = 0;
    manager->arena = arena;
    manager->manual_vehicle_control = false;
    manager->manual_vehicle = NULL;
}

DYNAMIC_ARRAY_DEFINE(uint16_t);

void vehicle_manager_spawn_vehicle(VehicleManager* manager, Parking* parking, VehicleType type) {
    LOG_TRACE("VEHICLE - SPAWN | TYPE %d", type);

    Arena* temp_arena = scratch_arena_get();

    uint16_tArray entries;
    DYNAMIC_ARRAY_INIT(entries);
    for (uint16_t i = 0; i < parking->entry_count; i++) {
        EntryExitSlot* entry = &parking->entries[i];
        if (!entry->slot.occupied) {
            DYNAMIC_ARRAY_PUSH(temp_arena, entries, i);
        }
    }

    size_t entry_count = DYNAMIC_ARRAY_COUNT(entries);
    if (entry_count == 0) {
        LOG_WARN("VEHICLE - SPAWN | NO ENTRIES AVAILABLE");
        return;
    }

    uint16_t entry_index;
    if (entry_count == 1) {
        entry_index = 0;
    } else {
        entry_index = random_0_to_n((uint16_t)entry_count);
    }
    EntryExitSlot* entry = &parking->entries[DYNAMIC_ARRAY_GET(entries, entry_index)];
    entry->slot.occupied = true;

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

    if (manager->manual_vehicle_control && manager->manual_vehicle == NULL) {
        manager->manual_vehicle = vehicle;
    }

    vehicle->type = type;
    VehicleModelList* model_list = &manager->model_lists[type];
    size_t model_count = DYNAMIC_ARRAY_COUNT(model_list->models);
    if (model_count == 0) {
        LOG_CRITICAL("VEHICLE - SPAWN | NO MODELS FOR TYPE %d", type);
    }
    VehicleModel* model = &model_list->models.items[random_0_to_n((uint16_t)model_count)];
    vehicle->model = model;
    vehicle->state.kind = VEHICLE_STATE_ENTERING;
    vehicle->speed = 1;
    vehicle->color = (VehicleColor)random_0_to_n((uint16_t)VEHICLE_COLOR_COUNT);

    vehicle->state.data.entering.entry = entry;
    vehicle->facing = entry->orientation == SLOT_ORIENTATION_WEST ? CARDINAL_DIRECTION_WEST
                                                                  : CARDINAL_DIRECTION_EAST;
    vehicle->front = parking_get_entry_slot_front(entry);
    vehicle->movement_dir = MOVEMENT_FORWARD;
    vehicle->next = NULL;

    vehicle_set_road_occupancy(vehicle, &parking->map, true);

    LOG_INFO("VEHICLE - SPAWNED AT (START - (X %d, Y %d), END - (X %d, Y %d))",
             vehicle->front.start.x,
             vehicle->front.start.y,
             vehicle->front.end.x,
             vehicle->front.end.y);

    arena_clear(temp_arena);
}

void vehicle_manager_load_models(VehicleManager* manager) {
    for (VehicleType vehicle_type = 0; vehicle_type < VEHICLE_TYPE_COUNT; vehicle_type++) {
        const char* directory = VEHICLE_MODEL_DIRECTORY[vehicle_type];
        vehicle_model_list_load(
          &manager->model_lists[vehicle_type], manager->arena, vehicle_type, directory);
    }
}

/** Autoamtcially moves the vehicle based on its current state */
static void vehicle_tick_move(Vehicle* vehicle, Parking* parking) {
    switch (vehicle->state.kind) {
        case VEHICLE_STATE_ENTERING:;
            // When entering, advance until we reach a road or we cannot advance anymore
            switch (vehicle_advance_check(vehicle, &parking->map, MOVEMENT_FORWARD)) {
                case VEHICLE_MOVEMENT_RESULT_SUCCESS:
                    vehicle_advance(vehicle, &parking->map, MOVEMENT_FORWARD);
                    break;
                case VEHICLE_MOVEMENT_RESULT_CANNOT_MOVE:
                    // Try to turn
                    if (vehicle_turn_check(vehicle, &parking->map, TURN_LEFT) ==
                        VEHICLE_MOVEMENT_RESULT_SUCCESS) {
                        vehicle_turn(vehicle, &parking->map, TURN_LEFT);
                    } else if (vehicle_turn_check(vehicle, &parking->map, TURN_RIGHT) ==
                               VEHICLE_MOVEMENT_RESULT_SUCCESS) {
                        vehicle_turn(vehicle, &parking->map, TURN_RIGHT);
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
            // Dumb algorithm :
            // - If you are next to a parking slot, park
            // - Otherwise move forward
            // - Otherwise turn (check if can turn)
            // For now just random move

            int random_move = random_0_to_n(10);
            if (random_move < 6) {
                if (vehicle_advance_check(vehicle, &parking->map, MOVEMENT_FORWARD) ==
                    VEHICLE_MOVEMENT_RESULT_SUCCESS) {
                    vehicle_advance(vehicle, &parking->map, MOVEMENT_FORWARD);
                }
            } else if (random_move < 8) {
                if (vehicle_turn_check(vehicle, &parking->map, TURN_LEFT) ==
                    VEHICLE_MOVEMENT_RESULT_SUCCESS) {
                    vehicle_turn(vehicle, &parking->map, TURN_LEFT);
                }
            } else {
                if (vehicle_turn_check(vehicle, &parking->map, TURN_RIGHT) ==
                    VEHICLE_MOVEMENT_RESULT_SUCCESS) {
                    vehicle_turn(vehicle, &parking->map, TURN_RIGHT);
                }
            }
            break;
        case VEHICLE_STATE_PARKED:
            // Decide if we should leave
            break;
        case VEHICLE_STATE_LEAVING:
            // Pathfinding towards the exit
            break;
        case VEHICLE_STATE_EXITING:
            // If it cannot advance, we just remove it, probably means that it is out of the parking
            if (vehicle_advance_check(vehicle, &parking->map, MOVEMENT_FORWARD) ==
                VEHICLE_MOVEMENT_RESULT_SUCCESS) {
                vehicle_advance(vehicle, &parking->map, MOVEMENT_FORWARD);
            }
            break;
        case VEHICLE_STATE_EXITED:
            LOG_CRITICAL("VEHICLE | TICK | VEHICLE HAS ALREADY EXITED");
            break;
        default:
            LOG_CRITICAL("VEHICLE | TICK | UNKNOWN STATE %d", vehicle->state.kind);
            break;
    }
}

static VehicleStateKind vehicle_tick_state_check_transition(Vehicle* vehicle, Parking* parking) {
    switch (vehicle->state.kind) {
        case VEHICLE_STATE_ENTERING:
            // Check if out of entrance
            if (is_vehicle_out_of_entrance(vehicle, vehicle->state.data.entering.entry)) {
                vehicle->state.data.entering.entry->slot.occupied = false;
                vehicle->state.kind = VEHICLE_STATE_SEARCHING;
            }
            break;
        case VEHICLE_STATE_SEARCHING:
            int16_t parking_spot_index = get_vehicle_in_parking_spot(vehicle, parking);
            if (parking_spot_index != -1) {
                vehicle->state.kind = VEHICLE_STATE_PARKED;
                vehicle->state.data.parked.parking_slot =
                  &parking->parking_slots[parking_spot_index];
                vehicle->state.data.parked.parking_slot->slot.occupied = true;
            } else {
                int16_t exit_index = get_vehicle_in_exit(vehicle, parking);
                if (exit_index != -1) {
                    vehicle->state.kind = VEHICLE_STATE_EXITING;
                    vehicle->state.data.exiting.exit = &parking->exits[exit_index];
                    vehicle->state.data.exiting.exit->slot.occupied = true;
                }
            }

            break;
        case VEHICLE_STATE_PARKED:
            if (!is_vehicle_in_parking_spot(vehicle, vehicle->state.data.parked.parking_slot)) {
                vehicle->state.data.parked.parking_slot->slot.occupied = false;
                vehicle->state.kind = VEHICLE_STATE_LEAVING;
            }
            break;
        case VEHICLE_STATE_LEAVING:
            int16_t exit_index = get_vehicle_in_exit(vehicle, parking);
            if (exit_index != -1) {
                vehicle->state.kind = VEHICLE_STATE_EXITING;
                vehicle->state.data.exiting.exit = &parking->exits[exit_index];
                vehicle->state.data.exiting.exit->slot.occupied = true;
            }
            break;
        case VEHICLE_STATE_EXITING:
            if (vehicle_advance_check(vehicle, &parking->map, MOVEMENT_FORWARD) !=
                VEHICLE_MOVEMENT_RESULT_SUCCESS) {
                vehicle->state.data.exiting.exit->slot.occupied = false;
                vehicle->state.kind = VEHICLE_STATE_EXITED;
            }
            break;
        case VEHICLE_STATE_EXITED:
            LOG_CRITICAL("VEHICLE | TICK | VEHICLE HAS ALREADY EXITED");
        default:
            LOG_CRITICAL("VEHICLE | TICK | UNKNOWN STATE %d", vehicle->state.kind);
    }

    return vehicle->state.kind;
}

void vehicle_manager_tick(VehicleManager* manager, Parking* parking) {
    Vehicle* current = manager->active_head;
    Vehicle* prev = NULL;
    while (current != NULL) {
        vehicle_set_road_occupancy(current, &parking->map, false);

        if (!manager->manual_vehicle_control) {
            vehicle_tick_move(current, parking);
        }

        VehicleStateKind current_state = current->state.kind;
        VehicleStateKind new_state = vehicle_tick_state_check_transition(current, parking);
        if (new_state != current_state) {
            switch (new_state) {
                case VEHICLE_STATE_PARKED:
                    LOG_INFO("VEHICLE - PARKED", manager->parked_vehicle_count);
                    manager->parked_vehicle_count++;
                    break;
                case VEHICLE_STATE_LEAVING:
                    LOG_INFO("VEHICLE - LEAVING", manager->parked_vehicle_count);
                    manager->parked_vehicle_count--;
                    break;
                case VEHICLE_STATE_ENTERING:
                    LOG_INFO("VEHICLE - ENTERING", manager->parked_vehicle_count);
                    break;
                case VEHICLE_STATE_SEARCHING:
                    LOG_INFO("VEHICLE - SEARCHING", manager->parked_vehicle_count);
                    break;
                case VEHICLE_STATE_EXITING:
                    LOG_INFO("VEHICLE - EXITING", manager->parked_vehicle_count);
                    break;
                case VEHICLE_STATE_EXITED:
                    if (manager->manual_vehicle_control) {
                        manager->manual_vehicle = NULL;
                    }
                    break;
            }
        }

        Vehicle* next = current->next;
        if (new_state == VEHICLE_STATE_EXITED) {
            if (prev == NULL) {
                manager->active_head = next;
            } else {
                prev->next = next;
            }

            if (current == manager->active_tail) {
                manager->active_tail = prev;
            }

            current->next = manager->free_head;
            manager->free_head = current;

        } else {
            vehicle_set_road_occupancy(current, &parking->map, true);
            prev = current;
        }
        current = next;
    }
}

static bool is_vehicle_out_of_entrance(Vehicle* vehicle, EntryExitSlot* entrance) {
    PositionLine front = vehicle->front;
    int front_car_y = front.start.y < front.end.y ? front.start.y : front.end.y;
    Position entrance_barrier = entrance->barrier_positions[0];

    int vehicle_width = vehicle_get_size(vehicle).width;
    int rear_car_y;
    switch (entrance->orientation) {
        case SLOT_ORIENTATION_EAST:
            rear_car_y = front_car_y - vehicle_width + 1;
            LOG_DEBUG("VEHICLE - CHECK EXIT | EAST | REAR Y %d, BARRIER Y %d",
                      rear_car_y,
                      entrance_barrier.y);
            break;
        case SLOT_ORIENTATION_WEST:
            rear_car_y = front_car_y + vehicle_width - 1;
            LOG_DEBUG("VEHICLE - CHECK EXIT | WEST | REAR Y %d, BARRIER Y %d",
                      rear_car_y,
                      entrance_barrier.y);
            break;
    }
    return rear_car_y < entrance_barrier.y;
}

static bool is_position_line_equal(PositionLine line1, PositionLine line2) {
    return (line1.start.x == line2.start.x && line1.start.y == line2.start.y &&
            line1.end.x == line2.end.x && line1.end.y == line2.end.y) ||
           (line1.start.x == line2.end.x && line1.start.y == line2.end.y &&
            line1.end.x == line2.start.x && line1.end.y == line2.start.y);
}

static bool is_vehicle_in_parking_spot(Vehicle* vehicle, ParkingSlot* slot) {
    PositionLine front = vehicle->front;
    PositionLine slot_front = parking_get_parking_slot_front(slot);
    return is_position_line_equal(front, slot_front);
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

    vehicle_set_road_occupancy(manager->manual_vehicle, map, false);
    if (vehicle_advance_check(manager->manual_vehicle, map, direction) !=
        VEHICLE_MOVEMENT_RESULT_SUCCESS) {
        return;
    }
    vehicle_advance(manager->manual_vehicle, map, direction);
    vehicle_set_road_occupancy(manager->manual_vehicle, map, true);
}

void vehicle_manager_manual_turn(VehicleManager* manager, Map* map, TurnDirection direction) {
    if (manager->manual_vehicle == NULL) {
        return;
    }

    vehicle_set_road_occupancy(manager->manual_vehicle, map, false);
    if (vehicle_turn_check(manager->manual_vehicle, map, direction) !=
        VEHICLE_MOVEMENT_RESULT_SUCCESS) {
        return;
    }
    vehicle_turn(manager->manual_vehicle, map, direction);
    vehicle_set_road_occupancy(manager->manual_vehicle, map, true);
}

void vehicle_manager_cleanup(VehicleManager* manager) {
    manager->active_head = NULL;
    manager->active_tail = NULL;
    manager->free_head = manager->active_head;
}
