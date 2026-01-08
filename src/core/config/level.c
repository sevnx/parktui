#include "level.h"
#include <stdlib.h>

const wchar_t* level_to_string(Level level) {
    switch (level) {
        case LEVEL_NORMAL:
            return L"NORMAL";
        case LEVEL_BUSY:
            return L"BUSY";
        case LEVEL_DIFFICULT:
            return L"DIFFICULT";
        case LEVEL_MANUAL:
            return L"MANUAL";
        default:
            return NULL;
    }
}
