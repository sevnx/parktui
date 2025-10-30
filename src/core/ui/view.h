#pragma once

#include "lib/alloc/arena.h"
#include "core/action.h"
#include "core/ui/view_list.h"
#include "lib/coords/size.h"

#include <stdbool.h>

#define SCREEN_WIDTH 140
#define SCREEN_HEIGHT 45

#define SCREEN_SIZE                                                                                \
    (Size) {                                                                                       \
        .width = SCREEN_WIDTH, .height = SCREEN_HEIGHT                                             \
    }

typedef struct {
    ViewKind screen_kind;
    void* view_ptr;

    /** Cleans up the windows */
    void (*view_cleanup_windows)(void* view_ptr);
    /** Initializes the windows */
    void (*view_init_windows)(void* view_ptr, Arena* arena, Size screen_size);
    /** Draws the view (static parts) */
    void (*view_draw)(void* view_ptr, Arena* frame);
    /** Refreshes the view (dynamic parts) */
    void (*view_refresh)(void* view_ptr, Arena* frame);
    /** Handles input events */
    void (*view_handle_input)(void* view_ptr, Action* action, bool* needs_redraw, int ch);

    bool needs_redraw;
} ParkTuiView;

void view_init(
  ParkTuiView* view,
  ViewKind screen_kind,
  void* view_ptr,
  void (*view_cleanup_windows)(void* view_ptr),
  void (*view_init_windows)(void* view_ptr, Arena* arena, Size size),
  void (*view_draw)(void* view_ptr, Arena* frame),
  void (*view_refresh)(void* view_ptr, Arena* frame),
  void (*view_handle_input)(void* view_ptr, Action* action, bool* needs_redraw, int ch));

void view_draw(Arena* frame, const ParkTuiView* view, Size screen_size);

void view_refresh(Arena* frame, const ParkTuiView* view);

void view_cleanup(ParkTuiView* view);
