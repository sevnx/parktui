#pragma once
#include "lib/ui/window.h"
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Waggregate-return"

#include "lib/coords/position.h"
#include "lib/coords/size.h"
#include <stdbool.h>

int get_centered_offset(int available, int required);

Position get_centered_position(Size available, Size required);

bool size_can_fit_in(Size available, Size required);

uint16_t window_get_bottom_height(ParkTuiWindow* window);
