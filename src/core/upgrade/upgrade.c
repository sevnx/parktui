#include "upgrade.h"
#include <assert.h>
#include <wchar.h>

#define UPGRADE_PRICE_MULTIPLIER_PERCENT 125

void upgrade_init(Upgrade* upgrade, UpgradeDescription* description) {
    assert(upgrade != NULL);
    assert(description != NULL);
    assert(wcslen(description->title) < UPGRADE_MAX_TITLE_LENGTH);
    assert(wcslen(description->description) < UPGRADE_MAX_DESCRIPTION_LENGTH);

    upgrade->description = description;
    upgrade->current_level = 0;
    upgrade->current_price = description->price;
}

void upgrade_buy_level(Upgrade* upgrade) {
    assert(upgrade != NULL);
    upgrade->current_level++;
    upgrade->current_price =
      upgrade->current_price * (double)UPGRADE_PRICE_MULTIPLIER_PERCENT / 100.0;
}
