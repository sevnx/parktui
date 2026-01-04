#pragma once
#include "core/upgrade/upgrade.h"
#include "lib/ui/terminal.h"
#include "lib/ui/window.h"
#include <stdbool.h>

typedef struct {
    ParkTuiWindow window;
    ParkTuiWindow indicator_top;
    ParkTuiWindow indicator_bottom;
    TermColor selected_color;

    uint8_t* selected_option;

    uint8_t grid_index;

    uint8_t max_options;

    Upgrade* upgrades;
    uint8_t total_upgrades;
    
    double* balance;
} UpgradeMenuSelect;

void upgrade_menu_select_init_data(UpgradeMenuSelect* upgrade_menu_select,
                                   uint8_t* selected_option,
                                   TermColor selected_color,
                                   Upgrade* upgrades,
                                   uint8_t total_upgrades,
                                   double* balance);

void upgrade_menu_select_init_windows(UpgradeMenuSelect* upgrade_menu_select,
                                      Arena* arena,
                                      Size size,
                                      Position position);

void upgrade_menu_select_draw(UpgradeMenuSelect* upgrade_menu_select, Arena* frame);

void upgrade_menu_select_refresh(UpgradeMenuSelect* upgrade_menu_select, Arena* frame);

void upgrade_menu_select_cleanup(UpgradeMenuSelect* upgrade_menu_select);

bool upgrade_menu_select_handle_input(UpgradeMenuSelect* upgrade_menu_select, int ch);
