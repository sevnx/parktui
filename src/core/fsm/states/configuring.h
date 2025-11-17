#pragma once

#include "core/config/level.h"
#include "core/fsm/action.h"
#include <stdbool.h>

typedef struct {
    Level level;
} ConfiguringState;

void fsm_state_configuring_on_enter(void* fsm);

void fsm_state_configuring_on_exit(void* fsm);

void fsm_state_configuring_on_frame(void* fsm, Action* action);

void fsm_state_configuring_on_input(void* fsm, Action* action, int ch);
