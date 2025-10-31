#pragma once

#include "ui/view_list.h"

typedef enum {
    ACTION_NOOP,
    ACTION_QUIT,
    ACTION_CHANGE_SCREEN,
    ACTION_POP_OVERLAY,
    ACTION_HANDLE_RESIZE,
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
    struct {
        char unused;
    } pop_overlay;
    struct {
        char unused;
    } handle_resize;
} ActionData;

typedef struct {
    ActionTag tag;
    ActionData data;
} Action;
