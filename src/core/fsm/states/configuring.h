#pragma once

#include "core/config/level.h"
#include "core/fsm/action.h"
#include "core/fsm/fsm.h"
#include <stdbool.h>

typedef struct {
    Level level;
    int8_t selected_map_index;
} ConfiguringState;

void fsm_state_configuring_on_enter(FSM* fsm, StateEnterPayload* payload);

void fsm_state_configuring_on_exit(FSM* fsm);

void fsm_state_configuring_on_frame(FSM* fsm, Action* action);

void fsm_state_configuring_on_input(FSM* fsm, Action* action, int ch);
