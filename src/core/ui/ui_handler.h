#pragma once

#include "view_stack.h"

typedef struct {
    Arena* ui_arena;
    Arena* frame_arena;
    ViewStack view_stack;
    Size term_size;
    bool needs_refresh;
    uint16_t default_frames_per_second;
} UIHandler;

void ui_init(UIHandler* handler,
             Arena* ui_arena,
             Arena* frame_arena,
             uint16_t default_frames_per_second);

/** Sets the base view of the UI, replacing the current one if any */
void ui_set_base(UIHandler* handler, void* view_ptr, ViewKind screen_kind, Size screen_size);

/** Resets the base view of the UI */
void ui_reset_base(UIHandler* handler);

/** Pushes an overlay view on top of the current one */
void ui_push_overlay(UIHandler* handler, void* view_ptr, ViewKind screen_kind, Size screen_size);

/** Pops the current overlay view, returning to the view below it */
void ui_pop_overlay(UIHandler* handler);

/** Draws the current view from scratch */
void ui_draw(UIHandler* handler);

/** Tries to refresh the current view if a refresh is requested */
void ui_try_refresh(UIHandler* handler);

/** Resizes the current view */
void ui_handle_resize(UIHandler* handler);

/** Handles input events for the current view by setting an action */
void ui_handle_input(UIHandler* handler, Action* action, int ch);

/** Is the UI handledr in a blocking state? */
bool ui_is_blocking(UIHandler* handler);

/** Gets the current screen kind */
ViewKind ui_get_current_kind(UIHandler* handler);

/** Cleans up the UI handler */
void ui_cleanup(UIHandler* handler);
