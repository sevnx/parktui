#include "core/fsm/states/configuring.h"
#include "core/config/level.h"
#include "core/config/session_config.h"
#include "core/fsm.h"
#include "core/ui/ui_handler.h"
#include "core/ui/views/welcome_view.h"
#include <stdlib.h>

void fsm_state_configuring_on_enter(void* fsm) {
    FSM* fsm_ptr = (FSM*)fsm;

    State* state = &fsm_ptr->states[STATE_CONFIGURING];
    ConfiguringState* configuring_state =
      arena_alloc(fsm_ptr->state_arena, sizeof(ConfiguringState));
    if (configuring_state == NULL) {
        fprintf(stderr, "Failed to allocate configuring state\n");
        exit(EXIT_FAILURE);
    }
    configuring_state->level = LEVEL_NORMAL;
    state->state_data = configuring_state;

    WelcomeView* welcome_view = arena_alloc(fsm_ptr->game->memory.ui_arena, sizeof(WelcomeView));
    if (welcome_view == NULL) {
        fprintf(stderr, "Failed to allocate welcome view\n");
        exit(EXIT_FAILURE);
    }

    welcome_view_init_data(welcome_view, &configuring_state->level);
    ui_set_base(&fsm_ptr->game->ui_handler,
                welcome_view,
                SCREEN_WELCOME,
                fsm_ptr->game->ui_handler.term_size);
}

void fsm_state_configuring_on_exit(void* fsm) {
    FSM* fsm_ptr = (FSM*)fsm;
    ConfiguringState* configuring_state = fsm_ptr->states[STATE_CONFIGURING].state_data;

    session_config_init_from_level(&fsm_ptr->session_config, configuring_state->level);
}

void fsm_state_configuring_on_frame(void* fsm) {
    (void)fsm;
}

void fsm_state_configuring_on_input(void* fsm, Action* action, int ch) {
    (void)fsm;
    (void)action;
    (void)ch;
}
