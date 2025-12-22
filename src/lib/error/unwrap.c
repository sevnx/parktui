#include "unwrap.h"

#ifdef DEBUG
#include "lib/error/exit.h"
#include <stdio.h>
#endif

void* unwrap_ptr(void* ptr, const char* expr) {
#ifdef DEBUG
    if (ptr == NULL) {
        EXIT_WITH_MESSAGE("NULL pointer: %s", expr);
    }
#else
    (void)expr;
#endif
    return ptr;
}

int unwrap_result(int result, const char* expr) {
#ifdef DEBUG
    if (result != 0) {
        EXIT_WITH_MESSAGE("Result value is not 0: %s", expr);
    }
#else
    (void)expr;
#endif
    return result;
}
