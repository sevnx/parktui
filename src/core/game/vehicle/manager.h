#pragma once

#include "core/game/parking.h"
#include "core/game/vehicle/vehicle.h"
#include "lib/alloc/arena.h"
#include "lib/collection/dynamic_array.h"
#include <stddef.h>

DYNAMIC_ARRAY_DEFINE(VehicleModel);
typedef struct VehicleModelList {
    VehicleType type;
    VehicleModelArray models;
} VehicleModelList;

void vehicle_model_list_load(VehicleModelList* list,
                             Arena* arena,
                             VehicleType type,
                             const char* directory);

typedef struct VehicleManager {
    Arena* arena;
    /** Head of the list of free vehicles */
    Vehicle* free_head;
    /** Head of the list of active vehicles */
    Vehicle* active_head;
    /** Tail of the list of active vehicles */
    Vehicle* active_tail;
    /** Models of the vehicles */
    VehicleModelList model_lists[VEHICLE_TYPE_COUNT];

    /** Number of parked cars */
    uint8_t parked_vehicle_count;

    /** Manual vehicle control */
    bool manual_vehicle_control;
    /** Manual vehicle */
    Vehicle* manual_vehicle;
} VehicleManager;

void vehicle_manager_init(VehicleManager* manager, Arena* arena);

void vehicle_manager_load_models(VehicleManager* manager);

void vehicle_manager_spawn_vehicle(VehicleManager* manager, Parking* parking, VehicleType type);

void vehicle_manager_tick(VehicleManager* manager, Parking* parking);

void vehicle_manager_toggle_manual_vehicle_control(VehicleManager* manager);

void vehicle_manager_manual_next(VehicleManager* manager);

void vehicle_manager_manual_advance(VehicleManager* manager, Map* map, MovementDirection direction);

void vehicle_manager_manual_turn(VehicleManager* manager, Map* map, TurnDirection direction);

void vehicle_manager_cleanup(VehicleManager* manager);
