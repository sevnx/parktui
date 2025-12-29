#include "random.h"
#include <stdlib.h>
#include <time.h>

void random_init(void) {
    srand((unsigned int)time(NULL));
}

double random_0_to_1(void) {
    return (double)rand() / RAND_MAX;
}

uint16_t random_0_to_n(uint16_t n) {
    if (n == 0) {
        return 0;
    }
    return (uint16_t)(rand() % (n + 1));
}
