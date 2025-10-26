#pragma once
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Waggregate-return"

#include "../utils/position.h"
#include "../utils/size.h"
#include <stdbool.h>

int get_centered_offset(int available, int required);

Position get_centered_position(Size available, Size required);

bool size_can_fit_in(Size available, Size required);
