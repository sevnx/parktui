#pragma once

#include "core/fsm/action.h"
#include <stdbool.h>

void fsm_state_paused_on_enter(void* fsm);

void fsm_state_paused_on_exit(void* fsm);

void fsm_state_paused_on_frame(void* fsm, Action* action);

void fsm_state_paused_on_input(void* fsm, Action* action, int ch);
