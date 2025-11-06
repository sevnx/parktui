#pragma once

#include "core/config/session_config.h"
#include "core/fsm/states.h"
#include "core/game.h"
#include "core/session.h"

typedef enum {
    FSM_LOOP_QUIT,
    FSM_LOOP_CONTINUE,
} FSMLoopStatus;

/** Represents a state in the FSM */
typedef struct {
    /** Data specific to the state */
    void* state_data;
    /** Called when the state is entered */
    void (*on_enter)(void* fsm);
    /** Called when the state is exited */
    void (*on_exit)(void* fsm);
    /** Called every frame */
    void (*on_frame)(void* fsm);
    /** Called when an input event is received */
    void (*on_input)(void* fsm, Action* action, int ch);
} State;

typedef struct {
    Game* game;
    State* states;
    SessionConfig session_config;
    Session* current_session;
    StateKind current_state;
    FSMLoopStatus loop_status;
    Arena* state_arena;
} FSM;

/** Initializes the FSM */
void fsm_init(FSM* fsm, Arena* arena, Game* game, StateKind initial_state);

/** Runs the FSM in an infinite loop */
void fsm_infinite_loop(FSM* fsm);

/** Transitions to a new state */
void fsm_transition_to(FSM* fsm, StateKind next_state);
