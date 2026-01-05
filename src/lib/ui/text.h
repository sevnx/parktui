#pragma once

#include "window.h"
#include <stdbool.h>

typedef enum {
    TEXT_HORIZONTAL_LEFT,
    TEXT_HORIZONTAL_RIGHT,
    TEXT_HORIZONTAL_CENTER,
    TEXT_HORIZONTAL_ABSOLUTE,
} TextHorizontalAlignment;

typedef enum {
    TEXT_VERTICAL_TOP,
    TEXT_VERTICAL_BOTTOM,
    TEXT_VERTICAL_CENTER,
    TEXT_VERTICAL_ABSOLUTE
} TextVerticalAlignment;

typedef struct {
    TextHorizontalAlignment horizontal_alignment;
    TextVerticalAlignment vertical_alignment;
    Position absolute;
    bool wrap;
} TextConfig;

void text_draw(
  Arena* arena, const ParkTuiWindow* window, TextConfig* config, const wchar_t* text, ...);
