#include "layout_utils.h"

#include <assert.h>
#include <stdio.h>

int get_centered_offset(int total, int required) {
    if (total < required) {
        fprintf(stderr, "Total size is less than required size (%d < %d)\n", total, required);	
        assert(total >= required);
    }
    return (total - required) / 2;
}

bool size_can_fit_in(ParkTuiSize size, ParkTuiSize required) {
    return size.width >= required.width && size.height >= required.height;
}

ParkTuiPosition get_centered_position(ParkTuiSize total, ParkTuiSize required) {
    return (ParkTuiPosition){ .x = (total.width - required.width) / 2,
                              .y = (total.height - required.height) / 2 };
}
