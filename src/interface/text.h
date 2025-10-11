#pragma once

#include "position.h"
#include "window.h"

typedef enum {
    TEXT_LINE_CENTERED,
    TEXT_LINE_LEFT,
    TEXT_LINE_RIGHT,
    TEXT_LINE_ABSOLUTE,
} TextAlignment;

typedef enum {
    TEXT_VERTICAL_TOP,
    TEXT_VERTICAL_CENTER,
    TEXT_VERTICAL_BOTTOM,
    TEXT_VERTICAL_ABSOLUTE
} TextVerticalPosition;

typedef struct {
    TextAlignment alignment;
    TextVerticalPosition vertical_position;
    ParkTuiPosition absolute;
} TextConfig;

void window_draw_text(ParkTuiWindow* window, TextConfig* config, const char* text, ...);
