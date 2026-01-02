#include "manager.h"
#include <assert.h>

void upgrade_manager_init(UpgradeManager* manager,
                          Arena* arena,
                          UpgradeDescription* upgrades,
                          size_t count) {
    assert(manager != NULL);
    assert(arena != NULL);
    assert(upgrades != NULL);

    manager->upgrades = arena_alloc(arena, sizeof(Upgrade) * count);
    for (size_t i = 0; i < count; i++) {
        upgrade_init(&manager->upgrades[i], &upgrades[i]);
    }
    manager->upgrade_count = count;
}
