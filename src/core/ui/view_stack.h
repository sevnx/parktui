#pragma once

#include "core/fsm/action.h"
#include "lib/alloc/arena.h"
#include "lib/coords/size.h"
#include "view.h"
#include "view_list.h"

#define MAX_STACK_DEPTH 4

typedef struct {
    ParkTuiView view;
    ArenaSnapshotSize entry_data_snapshot;
    ArenaSnapshotSize entry_view_snapshot;
} ViewStackEntry;

typedef struct {
    Arena* arena;
    ViewStackEntry base;
    ViewStackEntry overlays[MAX_STACK_DEPTH];
    uint8_t count;
} ViewStack;

void view_stack_init(ViewStack* stack, Arena* arena);

void view_stack_set_base(
  ViewStack* stack,
  ViewKind screen_kind,
  Size screen_size,
  void* view_ptr,
  void (*view_cleanup_windows)(void* view_ptr),
  void (*view_init_windows)(void* view_ptr, Arena* arena, Size screen_size),
  void (*view_draw)(void* view_ptr, Arena* frame),
  void (*view_refresh)(void* view_ptr, Arena* frame),
  void (*view_handle_input)(void* view_ptr, Action* action, bool* needs_redraw, int ch));

void view_stack_push_overlay(
  ViewStack* stack,
  ViewKind screen_kind,
  Size screen_size,
  void* view_ptr,
  void (*view_cleanup_windows)(void* view_ptr),
  void (*view_init_windows)(void* view_ptr, Arena* arena, Size screen_size),
  void (*view_draw)(void* view_ptr, Arena* frame),
  void (*view_refresh)(void* view_ptr, Arena* frame),
  void (*view_handle_input)(void* view_ptr, Action* action, bool* needs_redraw, int ch));

void view_stack_pop_overlay(ViewStack* stack);

void view_stack_resize_current(ViewStack* stack, Size size);

ParkTuiView* view_stack_get_current_view(ViewStack* stack);

void view_stack_cleanup(ViewStack* stack);
