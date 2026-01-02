#pragma once

#include "core/fsm/action.h"
#include "core/fsm/fsm.h"
#include <stdbool.h>

void fsm_state_upgrade_on_enter(FSM* fsm);

void fsm_state_upgrade_on_exit(FSM* fsm);

void fsm_state_upgrade_on_frame(FSM* fsm, Action* action);

void fsm_state_upgrade_on_input(FSM* fsm, Action* action, int ch);
