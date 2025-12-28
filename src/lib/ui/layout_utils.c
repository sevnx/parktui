#include "layout_utils.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

int get_centered_offset(int available, int required) {
    if (available < required) {
        fprintf(
          stderr, "Available size (%d) is less than required size (%d)\n", available, required);
        exit(EXIT_FAILURE);
    }
    return (available - required) / 2;
}

bool size_can_fit_in(Size available, Size required) {
    return available.width >= required.width && available.height >= required.height;
}

Position get_centered_position(Size available, Size required) {
    return (Position){ .x = (uint16_t)((available.width - required.width) / 2),
                       .y = (uint16_t)((available.height - required.height) / 2) };
}

uint16_t window_get_bottom_height(ParkTuiWindow* window) {
    return (uint16_t)(window->outer_win.position.y + window->outer_win.size.height - 1);
}
