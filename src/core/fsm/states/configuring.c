#include "core/fsm/states/configuring.h"
#include "core/config/level.h"
#include "core/config/session_config.h"
#include "core/fsm/fsm.h"
#include "core/ui/ui_handler.h"
#include "core/ui/views/welcome.h"
#include <stdlib.h>

void fsm_state_configuring_on_enter(void* fsm) {
    FSM* fsm_ptr = (FSM*)fsm;

    if (fsm_ptr->current_session != NULL) {
        session_cleanup(fsm_ptr->current_session);
        fsm_ptr->current_session = NULL;
    }

    State* state = &fsm_ptr->states[STATE_CONFIGURING];
    ConfiguringState* configuring_state =
      arena_alloc(fsm_ptr->arenas->fsm_state, sizeof(ConfiguringState));
    if (configuring_state == NULL) {
        fprintf(stderr, "Failed to allocate configuring state\n");
        exit(EXIT_FAILURE);
    }
    configuring_state->level = LEVEL_NORMAL;
    state->state_data = configuring_state;

    WelcomeView* welcome_view = arena_alloc(fsm_ptr->arenas->ui, sizeof(WelcomeView));
    if (welcome_view == NULL) {
        fprintf(stderr, "Failed to allocate welcome view\n");
        exit(EXIT_FAILURE);
    }

    welcome_view_init_data(welcome_view, &configuring_state->level);
    ui_set_base(fsm_ptr->ui, welcome_view, SCREEN_WELCOME, fsm_ptr->ui->term_size);
}

void fsm_state_configuring_on_exit(void* fsm) {
    FSM* fsm_ptr = (FSM*)fsm;
    ConfiguringState* configuring_state = fsm_ptr->states[STATE_CONFIGURING].state_data;

    session_config_init_from_level(&fsm_ptr->session_config, configuring_state->level);

    ui_reset_base(fsm_ptr->ui);
}

void fsm_state_configuring_on_frame(void* fsm, Action* action) {
    (void)fsm;
    (void)action;
}

void fsm_state_configuring_on_input(void* fsm, Action* action, int ch) {
    (void)fsm;
    (void)action;
    (void)ch;
}
