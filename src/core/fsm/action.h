#pragma once

#include "core/fsm/states.h"

typedef enum {
    ACTION_NOOP,
    ACTION_QUIT,
    ACTION_TRANSITION_TO,
    ACTION_HANDLE_RESIZE,
} ActionTag;

typedef union {
    struct {
        StateKind state;
    } transition_to;
    struct {
        char unused;
    } quit;
    struct {
        char unused;
    } noop;
    struct {
        char unused;
    } handle_resize;
} ActionData;

typedef struct {
    ActionTag tag;
    ActionData data;
} Action;
