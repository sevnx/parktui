#pragma once

#include "core/fsm/dialog.h"
#include "core/game/parking.h"
#include "core/game/vehicle/vehicle.h"
#include "lib/alloc/arena.h"
#include "lib/collection/dynamic_array.h"
#include <stddef.h>

DYNAMIC_ARRAY_DEFINE(VehicleModel);
typedef struct VehicleModelList {
    VehicleModelArray models;
} VehicleModelList;

void vehicle_model_list_load(VehicleModelList* list, Arena* arena, const char* directory);

typedef struct VehicleManager {
    Arena* arena;
    /** Head of the list of free vehicles */
    Vehicle* free_head;
    /** Head of the list of active vehicles */
    Vehicle* active_head;
    /** Tail of the list of active vehicles */
    Vehicle* active_tail;
    /** Models of the vehicles */
    VehicleModelList models;

    /** Next vehicle ID */
    int16_t next_vehicle_id;

    /** Session state */
    SessionState* state;

#ifdef DEBUG
    /** Manual vehicle control */
    bool manual_vehicle_control;
    /** Manual vehicle */
    Vehicle* manual_vehicle;
    /** Reverse manual vehicle control */
    bool reverse_manual_vehicle_control;
#endif
} VehicleManager;

typedef struct VehicleManagerIterator {
    Vehicle* current;
    Vehicle* prev;
} VehicleManagerIterator;

void vehicle_manager_init(VehicleManager* manager, Arena* arena, SessionState* state);

void vehicle_manager_load_models(VehicleManager* manager);

void vehicle_manager_spawn_vehicle(VehicleManager* manager, Parking* parking, uint32_t timestamp);

void vehicle_manager_iterator_init(VehicleManagerIterator* iterator, VehicleManager* manager);

void vehicle_manager_iterator_advance(VehicleManagerIterator* iterator);

bool vehicle_manager_iterator_has_next(VehicleManagerIterator* iterator);

VehicleStateKind vehicle_manager_tick_vehicle(VehicleManager* manager,
                                              VehicleManagerIterator* iterator,
                                              Parking* parking);

#ifdef DEBUG
void vehicle_manager_toggle_manual_vehicle_control(VehicleManager* manager);

void vehicle_manager_manual_next(VehicleManager* manager);

void vehicle_manager_manual_move(VehicleManager* manager, Map* map, Move move);

void vehicle_manager_toggle_reverse(VehicleManager* manager);
#endif

void vehicle_manager_cleanup(VehicleManager* manager);
