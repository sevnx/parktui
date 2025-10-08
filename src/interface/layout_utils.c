#include "layout_utils.h"

#include <assert.h>

int get_centered_offset(int total, int required) {
    assert(total >= required);
    return (total - required) / 2;
}
