#pragma once
#include "../../alloc/arena.h"
#include "../../ui/size.h"
#include "cell.h"

typedef struct Map {
    Cell** cell;
    Size size;
} Map;

#include "../parking.h"
void load_map(Map* map, const char* fileName, Arena* arena);
void draw_map(const Map* map);
void clear_map(Arena* arena);
