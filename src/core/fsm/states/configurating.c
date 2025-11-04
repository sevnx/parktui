#include "core/fsm/states/configurating.h"
#include "core/config.h"
#include "core/config/level.h"
#include "core/fsm.h"
#include "core/ui/ui_handler.h"
#include "core/ui/views/welcome_view.h"
#include <stdlib.h>

void fsm_state_configurating_on_enter(void* fsm) {
    FSM* fsm_ptr = (FSM*)fsm;
    fsm_ptr->session_config = (SessionConfig){ .level = DEFAULT_LEVEL };

    WelcomeView* welcome_view = arena_alloc(fsm_ptr->game->memory.ui_arena, sizeof(WelcomeView));
    if (welcome_view == NULL) {
        fprintf(stderr, "Failed to allocate welcome view\n");
        exit(EXIT_FAILURE);
    }

    welcome_view_init_data(welcome_view, &fsm_ptr->session_config.level);
    ui_set_base(&fsm_ptr->game->ui_handler, welcome_view, SCREEN_WELCOME);
    ui_handle_resize(&fsm_ptr->game->ui_handler);
    ui_draw(&fsm_ptr->game->ui_handler);
}

void fsm_state_configurating_on_exit(void* fsm) {
    FSM* fsm_ptr = (FSM*)fsm;

    ui_reset_base(&fsm_ptr->game->ui_handler);
}

void fsm_state_configurating_on_frame(void* fsm) {
    (void)fsm;
}

void fsm_state_configurating_on_input(void* fsm, Action* action, int ch) {
    FSM* fsm_ptr = (FSM*)fsm;

    ui_handle_input(&fsm_ptr->game->ui_handler, action, ch);
}
