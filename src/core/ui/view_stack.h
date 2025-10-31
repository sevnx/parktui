#pragma once

#include "core/action.h"
#include "lib/alloc/arena.h"
#include "view.h"
#include "view_list.h"

#define MAX_STACK_DEPTH 4

typedef struct {
    ParkTuiView view;
    ArenaSnapshotSize arena_snapshot;
} ViewStackEntry;

typedef struct {
    ViewStackEntry base;
    ViewStackEntry overlays[MAX_STACK_DEPTH];
    uint8_t count;
} ViewStack;

void view_stack_init(ViewStack* stack);

void view_stack_set_base(
  ViewStack* stack,
  Arena* arena,
  ViewKind screen_kind,
  void* view_ptr,
  void (*view_cleanup_windows)(void* view_ptr),
  void (*view_init_windows)(void* view_ptr, Arena* arena, Size screen_size),
  void (*view_draw)(void* view_ptr, Arena* frame),
  void (*view_refresh)(void* view_ptr, Arena* frame),
  void (*view_handle_input)(void* view_ptr, Action* action, bool* needs_redraw, int ch));

void view_stack_push_overlay(
  ViewStack* stack,
  Arena* arena,
  ViewKind screen_kind,
  void* view_ptr,
  void (*view_cleanup_windows)(void* view_ptr),
  void (*view_init_windows)(void* view_ptr, Arena* arena, Size screen_size),
  void (*view_draw)(void* view_ptr, Arena* frame),
  void (*view_refresh)(void* view_ptr, Arena* frame),
  void (*view_handle_input)(void* view_ptr, Action* action, bool* needs_redraw, int ch));

void view_stack_pop_overlay(ViewStack* stack, Arena* arena);

void view_stack_resize_current(ViewStack* stack, Arena* arena, Size size);

ViewStackEntry* view_stack_get_current(ViewStack* stack);

ParkTuiView* view_stack_get_current_view(ViewStack* stack);

void view_stack_cleanup(ViewStack* stack);
