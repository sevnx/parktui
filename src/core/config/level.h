#pragma once

#include <stdint.h>
#include <wchar.h>

typedef enum : int8_t {
    LEVEL_NORMAL = 0,
    LEVEL_NIGHTMARE,
    LEVEL_HELL,
    LEVEL_DEATH_SENTENCE,
} Level;

#define MAX_LEVEL LEVEL_DEATH_SENTENCE

#define LEVEL_COUNT (LEVEL_DEATH_SENTENCE + 1)

const wchar_t* level_to_string(Level level);
