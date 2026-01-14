#include "core/fsm/states/configuring.h"
#include "core/config/level.h"
#include "core/fsm/fsm.h"
#include "core/ui/ui_handler.h"
#include "core/ui/view_list.h"
#include "core/ui/views/map_select.h"
#include "core/ui/views/welcome.h"
#include "lib/ui/terminal.h"
#include <stdlib.h>

typedef enum {
    CONFIGURATION_STEP_WELCOME,
    CONFIGURATION_STEP_MAP_SELECT,
} ConfigurationStep;

void configuring_state_update_ui(FSM* fsm, ConfigurationStep step) {
    ui_reset_base(fsm->ui);

    ConfiguringState* configuring_state = fsm->states[STATE_CONFIGURING].state_data;
    switch (step) {
        case CONFIGURATION_STEP_WELCOME:
            WelcomeView* welcome_view = arena_alloc(fsm->arenas->ui, sizeof(WelcomeView));
            if (welcome_view == NULL) {
                fprintf(stderr, "Failed to allocate welcome view\n");
                exit(EXIT_FAILURE);
            }
            welcome_view_init_data(welcome_view, &configuring_state->level);
            ui_set_base(fsm->ui, welcome_view, SCREEN_WELCOME, fsm->ui->term_size);
            break;
        case CONFIGURATION_STEP_MAP_SELECT:
            MapSelectView* map_select_view = arena_alloc(fsm->arenas->ui, sizeof(MapSelectView));
            if (map_select_view == NULL) {
                fprintf(stderr, "Failed to allocate map select view\n");
                exit(EXIT_FAILURE);
            }
            map_select_view_init_data(
              map_select_view, &fsm->maps, &configuring_state->selected_map_index);
            ui_set_base(fsm->ui, map_select_view, SCREEN_MAP_SELECT, fsm->ui->term_size);
            break;
    }
}

void fsm_state_configuring_on_enter(FSM* fsm, StateEnterPayload* payload) {
    (void)payload;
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

    configuring_state_update_ui(fsm_ptr, CONFIGURATION_STEP_WELCOME);
}

void fsm_state_configuring_on_exit(FSM* fsm) {
    ConfiguringState* configuring_state = fsm->states[STATE_CONFIGURING].state_data;

    Map* selected_map = &DYNAMIC_ARRAY_GET(fsm->maps, configuring_state->selected_map_index);
    session_config_init(&fsm->session_config,
                        configuring_state->level,
                        selected_map,
                        fsm->game_config.vehicle_model_directory);

    ui_reset_base(fsm->ui);
}

void fsm_state_configuring_on_frame(FSM* fsm, Action* action) {
    (void)fsm;
    (void)action;
}

void fsm_state_configuring_on_input(FSM* fsm, Action* action, int ch) {
    ViewKind current_view = ui_get_current_kind(fsm->ui);

    switch (ch) {
        case TERM_ESC_KEY:
            if (current_view == SCREEN_MAP_SELECT) {
                configuring_state_update_ui(fsm, CONFIGURATION_STEP_WELCOME);
                action->tag = ACTION_RELOAD_CURRENT;
            }
            break;
        case '\n':
            if (current_view == SCREEN_WELCOME) {
                configuring_state_update_ui(fsm, CONFIGURATION_STEP_MAP_SELECT);
                action->tag = ACTION_RELOAD_CURRENT;
            } else if (current_view == SCREEN_MAP_SELECT) {
                action->tag = ACTION_TRANSITION_TO;
                action->data.transition_to.state = STATE_PLAYING;
            }
            break;
        case 'q':
            action->tag = ACTION_QUIT;
            break;
        default:
            break;
    }
}
