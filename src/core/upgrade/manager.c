#include "manager.h"
#include <assert.h>

void upgrade_manager_init(UpgradeManager* manager,
                          Arena* arena,
                          UpgradeDescription* upgrades,
                          uint8_t upgrade_count) {
    assert(manager != NULL);
    assert(arena != NULL);
    assert(upgrades != NULL);

    manager->upgrades = arena_alloc(arena, sizeof(Upgrade) * upgrade_count);
    for (uint8_t i = 0; i < upgrade_count; i++) {
        upgrade_init(&manager->upgrades[i], &upgrades[i]);
    }
    manager->upgrade_count = upgrade_count;
}
