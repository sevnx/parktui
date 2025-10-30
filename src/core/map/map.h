#pragma once
#include "../../alloc/arena.h"
#include "../../ui/size.h"
#include "cell.h"

typedef struct Map {
    Cell** cell;
    Size size;
} Map;

void load_map(Map* map, const char* fileName, Arena* arena);

