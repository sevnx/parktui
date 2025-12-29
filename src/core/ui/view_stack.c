#include "view_stack.h"
#include "lib/alloc/arena.h"
#include "view.h"
#include <assert.h>

ViewStackEntry* view_stack_get_current(ViewStack* stack);

void view_stack_init(ViewStack* stack, Arena* arena) {
    assert(stack != NULL);
    assert(arena != NULL);

    stack->arena = arena;
    stack->base = (ViewStackEntry){ .view = {
                                      .screen_kind = SCREEN_NONE,
                                      .view_ptr = NULL,
                                      .view_cleanup_windows = NULL,
                                      .view_init_windows = NULL,
                                      .view_draw = NULL,
                                      .view_refresh = NULL,
                                      .view_handle_input = NULL,
                                    } };
    stack->count = 0;
    for (int i = 0; i < MAX_STACK_DEPTH; i++) {
        stack->overlays[i] = (ViewStackEntry){ .view = {
                                                 .screen_kind = SCREEN_NONE,
                                                 .view_ptr = NULL,
                                                 .view_cleanup_windows = NULL,
                                                 .view_init_windows = NULL,
                                                 .view_draw = NULL,
                                                 .view_refresh = NULL,
                                                 .view_handle_input = NULL,
                                               } };
    }
}

void view_stack_set_base(ViewStack* stack,
                         ViewKind screen_kind,
                         Size screen_size,
                         void* view_ptr,
                         ViewCleanupWindowsCallback view_cleanup_windows,
                         ViewInitWindowsCallback view_init_windows,
                         ViewDrawCallback view_draw,
                         ViewRefreshCallback view_refresh,
                         ViewHandleInputCallback view_handle_input) {
    assert(stack != NULL);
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

    stack->base.entry_data_snapshot = arena_snapshot(stack->arena);
    view_init_windows(view_ptr, stack->arena, screen_size);
    stack->base.entry_view_snapshot = arena_snapshot(stack->arena);
}

void view_stack_push_overlay(ViewStack* stack,
                             ViewKind screen_kind,
                             Size screen_size,
                             void* view_ptr,
                             ViewCleanupWindowsCallback view_cleanup_windows,
                             ViewInitWindowsCallback view_init_windows,
                             ViewDrawCallback view_draw,
                             ViewRefreshCallback view_refresh,
                             ViewHandleInputCallback view_handle_input) {
    assert(stack != NULL);
    assert(view_ptr != NULL);

    ViewStackEntry* overlay = &stack->overlays[stack->count];

    overlay->view.screen_kind = screen_kind;
    overlay->view.view_ptr = view_ptr;

    overlay->view.view_cleanup_windows = view_cleanup_windows;
    overlay->view.view_init_windows = view_init_windows;
    overlay->view.view_draw = view_draw;
    overlay->view.view_refresh = view_refresh;
    overlay->view.view_handle_input = view_handle_input;

    overlay->entry_data_snapshot = arena_snapshot(stack->arena);
    view_init_windows(view_ptr, stack->arena, screen_size);
    overlay->entry_view_snapshot = arena_snapshot(stack->arena);

    stack->count++;
}

void view_stack_resize_current(ViewStack* stack, Size size) {
    assert(stack != NULL);
    assert(size.width > 0);
    assert(size.height > 0);

    ViewStackEntry* current = view_stack_get_current(stack);
    current->view.view_cleanup_windows(current->view.view_ptr);
    arena_restore(stack->arena, current->entry_data_snapshot);
    current->view.view_init_windows(current->view.view_ptr, stack->arena, size);
    current->entry_view_snapshot = arena_snapshot(stack->arena);
}

void view_stack_pop_overlay(ViewStack* stack) {
    assert(stack != NULL);
    assert(stack->count > 0);

    ViewStackEntry* previous = view_stack_get_current(stack);
    previous->view.view_cleanup_windows(previous->view.view_ptr);
    stack->count--;

    ViewStackEntry* new = view_stack_get_current(stack);
    arena_restore(stack->arena, new->entry_view_snapshot);
}

ViewStackEntry* view_stack_get_current(ViewStack* stack) {
    if (stack->count == 0) {
        return &stack->base;
    } else {
        return &stack->overlays[stack->count - 1];
    }
}

ParkTuiView* view_stack_get_current_view(ViewStack* stack) {
    assert(stack != NULL);

    ViewStackEntry* current = view_stack_get_current(stack);
    assert(current != NULL);
    return &current->view;
}

void view_stack_cleanup(ViewStack* stack) {
    assert(stack != NULL);

    for (int i = 0; i < stack->count; i++) {
        stack->overlays[i].view.view_cleanup_windows(stack->overlays[i].view.view_ptr);
    }

    stack->base.view.view_cleanup_windows(stack->base.view.view_ptr);
    stack->count = 0;
}
