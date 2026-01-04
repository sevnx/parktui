#pragma once
#include "core/upgrade/upgrade.h"
#include "lib/ui/terminal.h"
#include "lib/ui/window.h"
#include <stdbool.h>

typedef struct {
    ParkTuiWindow window;
    TermColor selected_color;
    int8_t* selected_option;
    int8_t grid_index;
    int8_t previous_grid_index;
    uint8_t max_options;
    size_t total_upgrades;
    size_t start_index;
    Upgrade* upgrades;
} UpgradeMenuSelect;

#define UPGRADE_MENU_SELECT_NONE -1

void upgrade_menu_select_init_data(UpgradeMenuSelect* upgrade_menu_select,
                                   int8_t* selected_option,
                                   uint8_t max_options,
                                   size_t total_upgrades,
                                   TermColor selected_color,
                                   Upgrade* upgrades);

void upgrade_menu_select_init_windows(UpgradeMenuSelect* upgrade_menu_select,
                                      Arena* arena,
                                      Size size,
                                      Position position);

void upgrade_menu_select_draw(UpgradeMenuSelect* upgrade_menu_select, Arena* frame);

void upgrade_menu_select_refresh(UpgradeMenuSelect* upgrade_menu_select, Arena* frame);

void upgrade_menu_select_cleanup(UpgradeMenuSelect* upgrade_menu_select);

bool upgrade_menu_select_handle_input(UpgradeMenuSelect* upgrade_menu_select, int ch);
