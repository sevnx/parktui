#include "upgrade.h"
#include <assert.h>
#include <wchar.h>

void upgrade_init(Upgrade* upgrade, UpgradeDescription* description) {
    assert(upgrade != NULL);
    assert(description != NULL);
    assert(wcslen(description->title) < UPGRADE_MAX_TITLE_LENGTH);
    assert(wcslen(description->description) < UPGRADE_MAX_DESCRIPTION_LENGTH);

    upgrade->description = description;
    upgrade->current_level = 0;
}
