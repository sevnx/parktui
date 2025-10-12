#pragma once
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Waggregate-return"

#include "position.h"
#include "size.h"
#include <stdbool.h>

int get_centered_offset(int available, int required);

ParkTuiPosition get_centered_position(ParkTuiSize available, ParkTuiSize required);

bool size_can_fit_in(ParkTuiSize available, ParkTuiSize required);
