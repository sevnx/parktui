#pragma once

#include "cell.h"
#include "lib/alloc/arena.h"
#include "lib/collection/dynamic_array.h"
#include "lib/coords/size.h"

typedef enum {
    MAP_LOAD_RESULT_SUCCESS,
    MAP_LOAD_RESULT_FAILED_TO_OPEN_FILE,
    MAP_LOAD_RESULT_FAILED_TO_PARSE_NAME,
    MAP_LOAD_RESULT_NAME_TOO_LONG,
    MAP_LOAD_RESULT_FAILED_TO_PARSE_DIMENSIONS,
    MAP_LOAD_RESULT_FAILED_TO_LOAD_MAP,
} MapLoadResult;

typedef struct Map {
    wchar_t* name;
    Cell** cells;
    Size size;
} Map;

DYNAMIC_ARRAY_DEFINE(Map);

void map_load_list(MapArray* maps, const char* dir_path, Arena* arena);

MapLoadResult map_load(Map* map, const char* file_path, Arena* arena);

void map_reset_occupancy(Map* map);

bool map_is_position_valid(const Map* map, Position position);

bool map_is_position_line_valid(const Map* map, PositionLine position_line);
