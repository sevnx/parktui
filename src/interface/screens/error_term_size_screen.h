#pragma once

#include "../screen.h"
#include "../window.h"

typedef struct {
    ParkTuiWindow window;
    int term_min_x;
    int term_min_y;
    int *current_x;
    int *current_y;
} ErrorTermSizeScreen;

void init_error_term_size_screen(
  ErrorTermSizeScreen* screen, int term_min_x, int term_min_y, int* current_x, int* current_y);

void initital_draw_error_term_size_screen(void* screen_ptr);

void refresh_draw_error_term_size_screen(void* screen_ptr);

void cleanup_error_term_size_screen(void* screen_ptr);

void handle_error_term_size_screen_input(void* screen_ptr, Action* action, int ch);
