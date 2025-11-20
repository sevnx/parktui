#pragma once

#include <stdint.h>

typedef struct {
    uint16_t x;
    uint16_t y;
} Position;

typedef struct {
    Position start;
    Position end;
} PositionLine;
