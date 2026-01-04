#pragma once

#include "core/upgrade/upgrade.h"
#include "lib/alloc/arena.h"

typedef struct {
    Upgrade* upgrades;
    size_t upgrade_count;
} UpgradeManager;

void upgrade_manager_init(UpgradeManager* manager,
                          Arena* arena,
                          UpgradeDescription* upgrades,
                          size_t count);

// void upgrade_manager_buy(UpgradeManager* manager);
