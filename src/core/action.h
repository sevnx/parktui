#pragma once

#include "../interface/screen_list.h"

typedef enum {
    ACTION_NOOP,
    ACTION_CHANGE_SCREEN,
} ActionTag;

typedef union {
    struct { ScreenKind screen; } change_screen;
    struct { } noop;
} ActionData;

typedef struct {
    ActionTag tag;
    ActionData data;
} Action;

void init_action(Action* action, ActionTag tag);