#pragma once

typedef enum {
    SCREEN_CURRENT = -3,
    SCREEN_NONE = -2,
    SCREEN_LAST_SELECTED = -1,
    SCREEN_GAME = 0,
    SCREEN_WELCOME,
    SCREEN_ERROR_TERM_SIZE,
} ScreenKind;
