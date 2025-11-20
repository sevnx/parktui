#pragma once

#include "cell.h"
#include "lib/alloc/arena.h"
#include "lib/coords/size.h"

typedef struct Map {
    Cell** cells;
    Size size;
} Map;

void map_load(Map* map, const char* file_path, Arena* arena);

bool map_is_position_valid(Map* map, Position position);

bool map_is_position_line_valid(Map* map, PositionLine position_line);
