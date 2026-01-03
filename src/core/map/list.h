#pragma once

#include "core/map/map.h"
#include "lib/collection/dynamic_array.h"

DYNAMIC_ARRAY_DEFINE(Map);

void map_list_load(MapArray* maps, const char* dir_path, Arena* arena);
