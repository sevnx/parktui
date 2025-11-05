#pragma once
#include "lib/alloc/arena.h"
#include "cell.h"
#include "lib/coords/size.h"

typedef struct Map {
    Cell** cells;
    Size size;
} Map;

void load_map(Map* map, const char* filePath, Arena* arena);
