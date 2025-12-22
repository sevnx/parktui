#pragma once

#include <stdio.h>
#include <stdlib.h>

#define EXIT_WITH_MESSAGE(fmt, ...)                                                                \
    do {                                                                                           \
        fprintf(stderr, "CRITICAL: " fmt "\n", ##__VA_ARGS__);                                     \
        exit(EXIT_FAILURE);                                                                        \
    } while (0)
