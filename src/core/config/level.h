#pragma once

#include <stdint.h>
#include <wchar.h>

typedef enum : int8_t {
    LEVEL_NORMAL = 0,
    LEVEL_BUSY,
    LEVEL_DIFFICULT,
    LEVEL_MANUAL,
} Level;

#define MAX_LEVEL LEVEL_MANUAL

#define LEVEL_COUNT (LEVEL_MANUAL + 1)

const wchar_t* level_to_string(Level level);
