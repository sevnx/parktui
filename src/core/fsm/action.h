#pragma once

#include "core/event/event.h"
#include "core/fsm/states.h"
#include "core/upgrade/upgrade.h"

typedef enum {
    ACTION_NOOP,
    /* Quit the FSM */
    ACTION_QUIT,
    /* Transition to a new state */
    ACTION_TRANSITION_TO,
    /* Trigger an event */
    ACTION_TRIGGER_EVENT,
    /* Purchase an upgrade */
    ACTION_UPGRADE_PURCHASED,
    /* Handle a resize event */
    ACTION_HANDLE_RESIZE,
    /* Reload the current view */
    ACTION_RELOAD_CURRENT,
} ActionTag;

typedef union {
    struct {
        StateKind state;
        StateEnterPayload payload;
    } transition_to;
    struct {
        Event* event;
    } trigger_event;
    struct {
        Upgrade* upgrade;
    } upgrade_purchased;
    struct {
        char unused;
    } quit;
    struct {
        char unused;
    } noop;
    struct {
        char unused;
    } handle_resize;
    struct {
        char unused;
    } reload_current;
} ActionData;

typedef struct {
    ActionTag tag;
    ActionData data;
} Action;
