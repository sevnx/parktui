#pragma once

#include "position.h"
#include "size.h"
#include <stdbool.h>

int get_centered_offset(int total, int required);

ParkTuiPosition get_centered_position(ParkTuiSize total, ParkTuiSize required);

bool size_can_fit_in(ParkTuiSize size, ParkTuiSize required);
