#pragma once

#include "../views/list.h"

typedef enum {
    ACTION_NOOP,
    ACTION_QUIT,
    ACTION_CHANGE_SCREEN,
} ActionTag;

typedef union {
    struct {
        ViewKind screen;
    } change_screen;
    struct {
        char unused;
    } quit;
    struct {
        char unused;
    } noop;
} ActionData;

typedef struct {
    ActionTag tag;
    ActionData data;
} Action;
