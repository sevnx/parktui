#pragma once

#include <wchar.h>

typedef enum {
    LEVEL_NONE = -1,
    LEVEL_NORMAL,
    LEVEL_NIGHTMARE,
    LEVEL_HELL,
    LEVEL_DEATH_SENTENCE,
} Level;

#define MAX_LEVEL LEVEL_DEATH_SENTENCE

const wchar_t* level_to_string(Level level);
