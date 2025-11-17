#include "random.h"
#include <stdlib.h>
#include <time.h>

void random_init(void) {
    srand((unsigned int)time(NULL));
}

double random_0_to_1(void) {
    return (double)rand() / RAND_MAX;
}
