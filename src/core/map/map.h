#pragma once
#include "cell.h"
#include "lib/alloc/arena.h"
#include "lib/coords/size.h"

typedef struct Map {
    Cell** cells;
    Size size;
} Map;

void load_map(Map* map, const char* file_path, Arena* arena);
