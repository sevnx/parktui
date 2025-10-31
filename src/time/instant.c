#include "instant.h"
#include "constants.h"

Instant instant_now(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (Instant){ .ts = ts };
}

int64_t instant_diff_ms(Instant* instant, Instant* other) {
    int64_t sec_diff = instant->ts.tv_sec - other->ts.tv_sec;
    int64_t ns_diff = instant->ts.tv_nsec - other->ts.tv_nsec;
    return sec_diff * MS_PER_SEC + ns_diff / NS_PER_MS;
}
