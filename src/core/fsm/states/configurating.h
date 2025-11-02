#pragma once

#include "core/action.h"
#include <stdbool.h>

void fsm_state_configurating_on_enter(void* fsm);

void fsm_state_configurating_on_exit(void* fsm);

void fsm_state_configurating_on_frame(void* fsm);

void fsm_state_configurating_on_input(void* fsm, Action* action, int ch);
