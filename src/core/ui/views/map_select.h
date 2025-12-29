#pragma once

#include "core/fsm/action.h"
#include "core/map/list.h"
#include "core/ui/components/menu_select.h"
#include "lib/ui/window.h"

typedef struct {
    ParkTuiWindow instructions;
    MenuSelect map_select;
} MapSelectView;

void map_select_view_init_data(MapSelectView* view, MapArray* maps, int8_t* selected_map_index);

void map_select_view_init_windows(void* view_ptr, Arena* arena, Size size);

void map_select_view_draw(void* view_ptr, Arena* frame);

void map_select_view_refresh(void* view_ptr, Arena* frame);

void map_select_view_cleanup_windows(void* view_ptr);

void map_select_view_handle_input(void* view_ptr, Action* action, bool* needs_redraw, int ch);
