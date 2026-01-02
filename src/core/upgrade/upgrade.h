#pragma once

#include "core/game/session_state.h"
#include <stddef.h>
#include <stdint.h>

#define UPGRADE_MAX_TITLE_LENGTH 32
#define UPGRADE_MAX_DESCRIPTION_LENGTH 64

typedef struct {
    wchar_t title[UPGRADE_MAX_TITLE_LENGTH];
    wchar_t description[UPGRADE_MAX_DESCRIPTION_LENGTH];
    uint16_t price;
    uint8_t max_level;
    SessionModifiers modifiers;
} UpgradeDescription;

typedef struct {
    UpgradeDescription* description;
    uint8_t current_level;
} Upgrade;

void upgrade_init(Upgrade* upgrade, UpgradeDescription* description);
