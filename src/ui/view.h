#pragma once

#include "../core/action.h"
#include "../views/list.h"

#define SCREEN_WIDTH 140
#define SCREEN_HEIGHT 45

#define SCREEN_SIZE                                                                                \
    (ParkTuiSize) {                                                                                \
        .width = SCREEN_WIDTH, .height = SCREEN_HEIGHT                                             \
    }

typedef struct {
    ViewKind screen_kind;
    void* view_ptr;
    void (*cleanup)(void* view_ptr);
    void (*draw)(void* view_ptr);
    void (*redraw)(void* view_ptr);
    void (*handle_input)(void* view_ptr, Action* action, int ch);
} ParkTuiView;

void view_init(ParkTuiView* view,
                 ViewKind screen_kind,
                 void* view_ptr,
                 void (*cleanup)(void* view_ptr),
                 void (*draw)(void* view_ptr),
                 void (*redraw)(void* view_ptr),
                 void (*handle_input)(void* view_ptr, Action* action, int ch));

void view_draw(ParkTuiView* view);

void view_redraw(ParkTuiView* view);
