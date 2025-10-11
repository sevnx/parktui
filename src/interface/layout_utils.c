#include "layout_utils.h"

#include <assert.h>

int get_centered_offset(int available, int required) {
    if (available < required) {
        assert(available >= required);
    }
    return (available - required) / 2;
}

bool size_can_fit_in(ParkTuiSize available, ParkTuiSize required) {
    return available.width >= required.width && available.height >= required.height;
}

ParkTuiPosition get_centered_position(ParkTuiSize available, ParkTuiSize required) {
    return (ParkTuiPosition){ .x = (available.width - required.width) / 2,
                              .y = (available.height - required.height) / 2 };
}
