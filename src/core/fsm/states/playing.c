#include "playing.h"
#include "core/fsm.h"
#include "core/session.h"
#include "core/ui/views/game_view.h"
#include <assert.h>
#include <stdlib.h>

// TODO: Remove once map is implemented
static int TEMP_PLACES_COUNT = 0;

void fsm_state_playing_on_enter(void* fsm) {
    FSM* fsm_ptr = (FSM*)fsm;

    if (fsm_ptr->current_session == NULL) {
        fsm_ptr->current_session = arena_alloc(fsm_ptr->game->memory.ui_arena, sizeof(Session));
        if (fsm_ptr->current_session == NULL) {
            fprintf(stderr, "Failed to allocate session\n");
            exit(EXIT_FAILURE);
        }
        session_init(fsm_ptr->current_session, fsm_ptr->session_config.level);
    }

    HUDData* hud_data = arena_alloc(fsm_ptr->game->memory.ui_arena, sizeof(HUDData));
    SessionState* session_state = &fsm_ptr->current_session->session_state;
    hud_data->occupied_places = &TEMP_PLACES_COUNT;
    hud_data->total_places = &TEMP_PLACES_COUNT;
    hud_data->satisfaction = &session_state->satisfaction;
    hud_data->balance = &session_state->balance;
    hud_data->time = &session_state->time;

    GameView* game_view = arena_alloc(fsm_ptr->game->memory.ui_arena, sizeof(GameView));
    if (game_view == NULL) {
        fprintf(stderr, "Failed to allocate game view\n");
        exit(EXIT_FAILURE);
    }

    game_view_init_data(game_view, hud_data, &TEMP_PLACES_COUNT);
    ui_set_base(&fsm_ptr->game->ui_handler, game_view, SCREEN_GAME);
}

void fsm_state_playing_on_exit(void* fsm) {
    FSM* fsm_ptr = (FSM*)fsm;

    ui_reset_base(&fsm_ptr->game->ui_handler);
}

void fsm_state_playing_on_frame(void* fsm) {
    FSM* fsm_ptr = (FSM*)fsm;
    SessionState* session_state = &fsm_ptr->current_session->session_state;
    assert(session_state != NULL);
    session_state->time++;
    fsm_ptr->game->ui_handler.needs_refresh = true;
}

void fsm_state_playing_on_input(void* fsm, Action* action, int ch) {
    FSM* fsm_ptr = (FSM*)fsm;

    switch (ch) {
        case 'q':
            action->tag = ACTION_QUIT;
            break;
        default:
            ui_handle_input(&fsm_ptr->game->ui_handler, action, ch);
            break;
    }
}
