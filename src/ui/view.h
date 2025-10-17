#pragma once

#include "../alloc/arena.h"
#include "../core/action.h"
#include "../views/list.h"

#include <stdbool.h>

#define SCREEN_WIDTH 140
#define SCREEN_HEIGHT 45

#define SCREEN_SIZE                                                                                \
    (Size) {                                                                                       \
        .width = SCREEN_WIDTH, .height = SCREEN_HEIGHT                                             \
    }

typedef struct ParkTuiView {
    ViewKind screen_kind;
    void* view_ptr;
    void (*cleanup)(void* view_ptr);
    void (*draw)(Arena* frame, const void* view_ptr);
    void (*redraw)(Arena* frame, const void* view_ptr);
    void (*handle_input)(void* view_ptr, Action* action, bool* needs_redraw, int ch);
    bool needs_redraw;
} ParkTuiView;

void view_init(ParkTuiView* view,
               ViewKind screen_kind,
               void* view_ptr,
               void (*cleanup)(void* view_ptr),
               void (*draw)(Arena* frame, const void* view_ptr),
               void (*redraw)(Arena* frame, const void* view_ptr),
               void (*handle_input)(void* view_ptr, Action* action, bool* needs_redraw, int ch));

void view_draw(Arena* frame, const ParkTuiView* view);

void view_redraw(Arena* frame, const ParkTuiView* view);

void view_cleanup(ParkTuiView* view);
