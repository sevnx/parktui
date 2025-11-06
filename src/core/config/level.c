#include "level.h"
#include <stdlib.h>

const char* level_to_string(Level level) {
    switch (level) {
        case LEVEL_NORMAL:
            return "NORMAL";
        case LEVEL_NIGHTMARE:
            return "NIGHTMARE";
        case LEVEL_HELL:
            return "HELL";
        case LEVEL_DEATH_SENTENCE:
            return "DEATH SENTENCE";
        case LEVEL_NONE:
        default:
            return NULL;
    }
}
