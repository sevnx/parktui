#pragma once

#include "core/config/game_config.h"
#include "core/config/session_config.h"
#include "core/fsm/action.h"
#include "core/fsm/dialog.h"
#include "core/fsm/states.h"
#include "core/game/game.h"
#include "core/game/session.h"
#include "core/map/list.h"
#include "core/ui/ui_handler.h"

typedef enum {
    FSM_LOOP_QUIT,
    FSM_LOOP_CONTINUE,
} FSMLoopStatus;

typedef struct FSM FSM;

/** Represents a state in the FSM */
typedef struct {
    /** Data specific to the state */
    void* state_data;
    /** Called when the state is entered */
    void (*on_enter)(FSM* fsm);
    /** Called when the state is exited */
    void (*on_exit)(FSM* fsm);
    /** Called every frame */
    void (*on_frame)(FSM* fsm, Action* action);
    /** Called when an input event is received */
    void (*on_input)(FSM* fsm, Action* action, int ch);
} State;

struct FSM {
    // --- GAME ELEMENTS --- //
    GameArenas* arenas;
    UIHandler* ui;

    // --- FSM ELEMENTS --- //
    FSMLoopStatus status;
    State* states;
    StateKind current_state;

    // --- STATE ELEMENTS --- //
    DialogContext dialog_context;
    GameConfig game_config;
    SessionConfig session_config;
    Session* current_session;
    MapArray maps;
};

/** Initializes the FSM */
void fsm_init(FSM* fsm,
              GameArenas* arenas,
              UIHandler* ui_handler,
              GameConfig game_config,
              StateKind initial_state);

/** Runs the FSM in an infinite loop */
void fsm_infinite_loop(FSM* fsm);

/** Transitions to a new state */
void fsm_transition_to(FSM* fsm, StateKind next_state);
