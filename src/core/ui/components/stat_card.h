#pragma once

#include "lib/ui/window.h"
#include <stdint.h>

typedef struct {
    ParkTuiWindow label_window;
    ParkTuiWindow value_window;
} StatCard;

void stat_card_init_windows(StatCard* stat_card, Arena* arena, Size size, Position position);

void stat_card_draw(StatCard* stat_card, Arena* frame, const wchar_t* label, const wchar_t* value);

void stat_card_cleanup(StatCard* stat_card);
