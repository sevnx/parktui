#include "view_stack.h"
#include "view.h"
#include <assert.h>

void view_stack_init(ViewStack* stack) {
    assert(stack != NULL);

    stack->base = (ViewStackEntry){ .view = { .screen_kind = SCREEN_NONE,
                                              .view_ptr = NULL,
                                              .view_cleanup_windows = NULL,
                                              .view_init_windows = NULL,
                                              .view_draw = NULL,
                                              .view_refresh = NULL,
                                              .view_handle_input = NULL,
                                              .needs_redraw = false } };
    stack->count = 0;
    for (int i = 0; i < MAX_STACK_DEPTH; i++) {
        stack->overlays[i] = (ViewStackEntry){ .view = { .screen_kind = SCREEN_NONE,
                                                         .view_ptr = NULL,
                                                         .view_cleanup_windows = NULL,
                                                         .view_init_windows = NULL,
                                                         .view_draw = NULL,
                                                         .view_refresh = NULL,
                                                         .view_handle_input = NULL,
                                                         .needs_redraw = false } };
    }
}

void view_stack_set_base(
  ViewStack* stack,
  Arena* arena,
  ViewKind screen_kind,
  void* view_ptr,
  void (*view_cleanup_windows)(void* view_ptr),
  void (*view_init_windows)(void* view_ptr, Arena* arena, Size screen_size),
  void (*view_draw)(void* view_ptr, Arena* frame),
  void (*view_refresh)(void* view_ptr, Arena* frame),
  void (*view_handle_input)(void* view_ptr, Action* action, bool* needs_redraw, int ch)) {
    assert(stack != NULL);
    assert(arena != NULL);
    assert(view_ptr != NULL);

    if (stack->base.view.view_ptr != NULL) {
        stack->base.view.view_cleanup_windows(stack->base.view.view_ptr);
    }

    stack->base.view.screen_kind = screen_kind;
    stack->base.view.view_ptr = view_ptr;

    stack->base.view.view_cleanup_windows = view_cleanup_windows;
    stack->base.view.view_init_windows = view_init_windows;
    stack->base.view.view_draw = view_draw;
    stack->base.view.view_refresh = view_refresh;
    stack->base.view.view_handle_input = view_handle_input;

    stack->base.view.needs_redraw = false;
    stack->base.arena_snapshot = arena_snapshot(arena);
}

void view_stack_push_overlay(
  ViewStack* stack,
  Arena* arena,
  ViewKind screen_kind,
  void* view_ptr,
  void (*view_cleanup_windows)(void* view_ptr),
  void (*view_init_windows)(void* view_ptr, Arena* arena, Size screen_size),
  void (*view_draw)(void* view_ptr, Arena* frame),
  void (*view_refresh)(void* view_ptr, Arena* frame),
  void (*view_handle_input)(void* view_ptr, Action* action, bool* needs_redraw, int ch)) {
    assert(stack != NULL);
    assert(arena != NULL);
    assert(view_ptr != NULL);

    ViewStackEntry* overlay = &stack->overlays[stack->count];

    overlay->view.screen_kind = screen_kind;
    overlay->view.view_ptr = view_ptr;

    overlay->view.view_cleanup_windows = view_cleanup_windows;
    overlay->view.view_init_windows = view_init_windows;
    overlay->view.view_draw = view_draw;
    overlay->view.view_refresh = view_refresh;
    overlay->view.view_handle_input = view_handle_input;

    overlay->view.needs_redraw = false;
    overlay->arena_snapshot = arena_snapshot(arena);

    stack->count++;
}

void view_stack_resize_current(ViewStack* stack, Arena* arena, Size size) {
    assert(stack != NULL);
    assert(arena != NULL);
    assert(size.width > 0);
    assert(size.height > 0);

    ViewStackEntry* current = view_stack_get_current(stack);
    current->view.view_cleanup_windows(current->view.view_ptr);
    arena_restore(arena, current->arena_snapshot);
    current->view.view_init_windows(current->view.view_ptr, arena, size);
}

void view_stack_pop_overlay(ViewStack* stack, Arena* arena) {
    assert(stack != NULL);
    assert(stack->count > 0);

    ViewStackEntry* current = view_stack_get_current(stack);
    current->view.view_cleanup_windows(current->view.view_ptr);
    arena_restore(arena, current->arena_snapshot);
    stack->count--;

    arena_restore(arena, stack->overlays[stack->count].arena_snapshot);
}

ViewStackEntry* view_stack_get_current(ViewStack* stack) {
    if (stack->count == 0) {
        return &stack->base;
    } else {
        return &stack->overlays[stack->count - 1];
    }
}

ParkTuiView* view_stack_get_current_view(ViewStack* stack) {
    return &view_stack_get_current(stack)->view;
}

void view_stack_cleanup(ViewStack* stack) {
    assert(stack != NULL);

    for (int i = 0; i < stack->count; i++) {
        stack->overlays[i].view.view_cleanup_windows(stack->overlays[i].view.view_ptr);
    }

    stack->base.view.view_cleanup_windows(stack->base.view.view_ptr);
    stack->count = 0;
}