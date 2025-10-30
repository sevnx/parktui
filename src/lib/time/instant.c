#include "instant.h"
#include "constants.h"

Instant instant_now(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts;
}

int64_t instant_diff_ms(Instant* instant, Instant* other) {
    int64_t sec_diff = instant->tv_sec - other->tv_sec;
    int64_t ns_diff = instant->tv_nsec - other->tv_nsec;
    return sec_diff * MS_PER_SEC + ns_diff / NS_PER_MS;
}
