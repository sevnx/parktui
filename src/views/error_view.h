#pragma once

#include "../ui/view.h"
#include "../ui/window.h"

typedef struct {
    ParkTuiWindow window;
    ParkTuiSize term_min_size;
    ParkTuiSize* current_size;
} ErrorTermSizeView;

void error_term_size_view_init(ErrorTermSizeView* view,
                               ParkTuiSize term_min_size,
                               ParkTuiSize* current_size);

void error_term_size_view_draw(void* view_ptr);

void error_term_size_view_redraw(void* view_ptr);

void error_term_size_view_cleanup(void* view_ptr);

void error_term_size_view_handle_input(void* view_ptr, Action* action, int ch);
