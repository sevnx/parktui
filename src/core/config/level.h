#pragma once

#include <stdint.h>
#include <wchar.h>

typedef enum : int8_t {
    LEVEL_NORMAL = 0,
    LEVEL_BUSY,
    LEVEL_DIFFICULT,
} Level;

#define MAX_LEVEL LEVEL_DIFFICULT

#define LEVEL_COUNT (LEVEL_DIFFICULT + 1)

const wchar_t* level_to_string(Level level);
