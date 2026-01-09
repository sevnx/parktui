#pragma once

#include "core/fsm/action.h"
#include "core/game/parking.h"
#include "core/game/vehicle/manager.h"
#include "core/map/map.h"
#include "lib/alloc/arena.h"
#include "lib/ncurses/ncurses_portable.h"
#include "lib/ui/window.h"

/** Data displayed in the HUD. */
typedef struct {
    uint8_t* occupied_places;
    uint8_t* total_places;
    /** Satisfaction value (0.0 to 1.0) */
    double* satisfaction;
    /** Balance state in dollars */
    double* balance;
    /** Time since start in seconds */
    SessionTime* time;
} HUDData;

typedef struct {
    HUDData* hud_data;
    ParkTuiWindow hud;
    ParkTuiWindow middle;
    ParkTuiWindow status_bar;
    VehicleManager* vehicle_manager;
    Map* map;
    Parking* parking;
} SessionView;

void session_view_init_data(SessionView* view,
                            VehicleManager* vehicle_manager,
                            HUDData* hud_data,
                            Parking* parking);

void session_view_init_windows(void* view_ptr, Arena* arena, Size screen_size);

void session_view_draw(void* view_ptr, Arena* frame);

void session_view_refresh(void* view_ptr, Arena* frame);

void session_view_cleanup_windows(void* view_ptr);

void session_view_handle_input(void* view_ptr, Action* action, bool* needs_redraw, int ch);
