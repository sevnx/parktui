#pragma once

#include "view_stack.h"

typedef struct {
    Arena* ui_arena;
    Arena* frame_arena;
    ViewStack view_stack;
    Size term_size;
    bool needs_refresh;
} UIHandler;

void ui_init(UIHandler* handler, Arena* ui_arena, Arena* frame_arena);

/// --- VIEW OPERATIONS --- ///

/** Sets the base view of the UI, replacing the current one if any */
void ui_set_base(UIHandler* handler, void* view_ptr, ViewKind screen_kind);

/** Pushes an overlay view on top of the current one */
void ui_push_overlay(UIHandler* handler, void* view_ptr, ViewKind screen_kind);

/** Pops the current overlay view, returning to the view below it */
void ui_pop_overlay(UIHandler* handler);

/** Requests a refresh of the current view */
void ui_request_refresh(UIHandler* handler);

/// --- DRAW OPERATIONS --- ///

/** Draws the current view from scratch */
void ui_draw(UIHandler* handler);

/** Tries to refresh the current view if a refresh is requested */
void ui_try_refresh(UIHandler* handler);

/// --- HANDLERS --- ///

/** Resizes the current view */
void ui_handle_resize(UIHandler* handler);

/** Handles input events for the current view by setting an action */
void ui_handle_input(UIHandler* handler, Action* action, int ch);

/// --- GETTERS --- ///

/** Gets the current screen kind */
ViewKind ui_get_current_kind(UIHandler* handler);

/** Get mutable terminal size */
Size* ui_get_mut_term_size(UIHandler* handler);

/// --- CLEANUP --- ///

/** Cleans up the UI handler */
void ui_cleanup(UIHandler* handler);
