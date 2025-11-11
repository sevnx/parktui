#include "level.h"
#include <stdlib.h>

const wchar_t* level_to_string(Level level) {
    switch (level) {
        case LEVEL_NORMAL:
            return L"NORMAL";
        case LEVEL_NIGHTMARE:
            return L"NIGHTMARE";
        case LEVEL_HELL:
            return L"HELL";
        case LEVEL_DEATH_SENTENCE:
            return L"DEATH SENTENCE";
        case LEVEL_NONE:
        default:
            return NULL;
    }
}
