#pragma once

#include "../screen.h"
#include "../window.h"

typedef struct {
    ParkTuiWindow window;
    ParkTuiSize term_min_size;
    ParkTuiSize* current_size;
} ErrorTermSizeScreen;

void init_error_term_size_screen(ErrorTermSizeScreen* screen,
                                 ParkTuiSize term_min_size,
                                 ParkTuiSize* current_size);

void initial_draw_error_term_size_screen(void* screen_ptr);

void refresh_draw_error_term_size_screen(void* screen_ptr);

void cleanup_error_term_size_screen(void* screen_ptr);

void handle_error_term_size_screen_input(void* screen_ptr, Action* action, int ch);
