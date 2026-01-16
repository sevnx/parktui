#pragma once

#include "lib/alloc/arena.h"
#include "lib/coords/position.h"
#include "lib/ui/window.h"
#include <stdbool.h>

#define PROGRESS_BAR_HEIGHT 3
#define PROGRESS_BAR_VALUE_WIDTH 12

typedef struct {
    ParkTuiWindow label_window;
    ParkTuiWindow bar_window;
    ParkTuiWindow value_window;
    bool is_centered; // For values that range from negative to positive (centered at 0)
} ProgressBar;

void progress_bar_init_windows(
  ProgressBar* bar, Arena* arena, uint16_t width, Position position, bool is_centered);

void progress_bar_draw(
  ProgressBar* bar, Arena* frame, const wchar_t* label, double value, double min, double max);

void progress_bar_cleanup(ProgressBar* bar);
