#pragma once

#include "../screen.h"
#include "../window.h"
#include <string.h>

typedef struct {
    ParkTuiWindow title_window;
    ParkTuiWindow prompt_window;
    ParkTuiWindow copyright_window;
} WelcomeScreen;

void init_welcome_screen(WelcomeScreen* screen, int width, int height, int start_x, int start_y);

void initital_draw_welcome_screen(void* screen_ptr);

void refresh_draw_welcome_screen(void* screen_ptr);

void cleanup_welcome_screen(void* screen_ptr);

void handle_welcome_screen_input(void* screen_ptr, Action* action, int ch);
