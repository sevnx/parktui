#pragma once
#include "../../alloc/arena.h"
#include "../../shared/size.h"
#include "cell.h"

typedef struct Map {
    Cell** cell;
    Size size;
} Map;

void load_map(Map* map, const char* filePath, Arena* arena);

