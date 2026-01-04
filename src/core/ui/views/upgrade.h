#pragma once

#include "core/fsm/action.h"
#include "core/ui/components/upgrade_menu_select.h"
#include "core/ui/view_list.h"
#include "core/upgrade/upgrade.h"
#include "lib/ui/window.h"

typedef struct {
    ParkTuiWindow title;
    ParkTuiWindow money;
    ParkTuiWindow instructions;
    UpgradeMenuSelect menu;
    int8_t selected_upgrade;

    double* balance;
} UpgradeView;

#define NB_UPGRADE_SHOWN 6

void upgrade_view_init_data(UpgradeView* view,
                            Upgrade* upgrades,
                            double* balance,
                            size_t upgrade_count);

void upgrade_view_init_windows(void* view_ptr, Arena* arena, Size size);

void upgrade_view_draw(void* view_ptr, Arena* frame);

void upgrade_view_refresh(void* view_ptr, Arena* frame);

void upgrade_view_cleanup_windows(void* view_ptr);

void upgrade_view_handle_input(void* view_ptr, Action* action, bool* needs_redraw, int ch);
