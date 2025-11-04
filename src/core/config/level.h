#pragma once

typedef enum {
    LEVEL_NONE = -1,
    LEVEL_NORMAL,
    LEVEL_NIGHTMARE,
    LEVEL_HELL,
    LEVEL_DEATH_SENTENCE,
} Level;

#define DEFAULT_LEVEL LEVEL_NORMAL
#define MAX_LEVEL LEVEL_DEATH_SENTENCE

const char* level_to_string(Level level);
