#include "unwrap.h"

#ifdef DEBUG
#include "lib/logger/logger.h"
#endif

void* unwrap_ptr(void* ptr, const char* expr) {
    #ifdef DEBUG
    if (ptr == NULL) {
        LOG_CRITICAL("NULL pointer: %s", expr);
    }
    #else
    (void)expr;
    #endif
    return ptr;
    
}

int unwrap_result(int result, const char* expr) {
    #ifdef DEBUG
    if (result != 0) {
        LOG_CRITICAL("Result value is not 0: %s", expr);
    }
    #else
    (void)expr;
    #endif
    return result;
}