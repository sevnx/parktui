#pragma once

#include "../core/action.h"
#include "screen_list.h"

#define SCREEN_WIDTH 140
#define SCREEN_HEIGHT 45

#define SCREEN_SIZE                                                                                \
    (ParkTuiSize) {                                                                                \
        .width = SCREEN_WIDTH, .height = SCREEN_HEIGHT                                             \
    }

typedef struct {
    ScreenKind screen_kind;
    void* screen_ptr;
    void (*cleanup_screen)(void* screen_ptr);
    void (*initial_draw_screen)(void* screen_ptr);
    void (*refresh_draw_screen)(void* screen_ptr);
    void (*handle_input)(void* screen_ptr, Action* action, int ch);
} ParkTuiScreen;

void init_screen(ParkTuiScreen* screen,
                 ScreenKind screen_kind,
                 void* screen_ptr,
                 void (*cleanup_screen)(void* screen_ptr),
                 void (*initial_draw_screen)(void* screen_ptr),
                 void (*refresh_draw_screen)(void* screen_ptr),
                 void (*handle_input)(void* screen_ptr, Action* action, int ch));

void initial_draw_screen(ParkTuiScreen* screen);

void refresh_draw_screen(ParkTuiScreen* screen);
