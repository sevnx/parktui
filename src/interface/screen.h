#pragma once

#include "../core/action.h"
#include "screen_list.h"

#define SCREEN_WIDTH 150
#define SCREEN_HEIGHT 50

typedef struct {
    ScreenKind screen_kind;
    void* screen_ptr;
    void (*cleanup_screen)(void* screen_ptr);
    void (*draw_screen)(void* screen_ptr);
    void (*handle_input)(void* screen_ptr, Action* action, int ch);
} ParkTuiScreen;

void init_screen(ParkTuiScreen* screen,
                 ScreenKind screen_kind,
                 void* screen_ptr,
                 void (*cleanup_screen)(void* screen_ptr),
                 void (*draw_screen)(void* screen_ptr),
                 void (*handle_input)(void* screen_ptr, Action* action, int ch));

void draw_screen(ParkTuiScreen* screen);
