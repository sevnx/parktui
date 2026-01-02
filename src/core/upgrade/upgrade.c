#include "upgrade.h"
#include <assert.h>

void upgrade_init(Upgrade* upgrade, UpgradeDescription* description) {
    assert(upgrade != NULL);
    assert(description != NULL);

    upgrade->description = description;
    upgrade->current_level = 0;
}
