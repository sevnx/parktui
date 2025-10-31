#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Waggregate-return"

#include <stdint.h>
#include <time.h>

typedef struct {
    struct timespec ts;
} Instant;

Instant instant_now(void);

/** Returns the difference in milliseconds between two instants. */
int64_t instant_diff_ms(Instant* instant, Instant* other);
