#pragma once

#include "core/fsm/action.h"
#include "core/ui/components/upgrade_menu_select.h"
#include "core/upgrade/upgrade.h"
#include "lib/ui/window.h"

typedef struct {
    ParkTuiWindow title;
    ParkTuiWindow money;
    ParkTuiWindow instructions;
    UpgradeMenuSelect menu;
    uint8_t selected_upgrade;
    Upgrade* upgrades;
    double* balance;
} UpgradeView;

#define NB_UPGRADE_SHOWN 6

void upgrade_view_init_data(UpgradeView* view,
                            Upgrade* upgrades,
                            uint8_t upgrade_count,
                            double* balance);

void upgrade_view_init_windows(void* view_ptr, Arena* arena, Size size);

void upgrade_view_draw(void* view_ptr, Arena* frame);

void upgrade_view_refresh(void* view_ptr, Arena* frame);

void upgrade_view_cleanup_windows(void* view_ptr);

void upgrade_view_handle_input(void* view_ptr, Action* action, bool* needs_redraw, int ch);
