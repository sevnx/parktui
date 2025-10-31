#pragma once
#include "core/direction.h"
#include "slot.h"

typedef enum {
    WALL,
    ROAD,
    PARKING_SLOT,
    PARKING_SLOT_INDICATOR,
    ENTRY,
    EXIT,
    TICKETMACHINE,
} CellType;

typedef union {
    struct {
        char unused;
    } wall;
    struct {
        Direction* directions;
        uint8_t directionCount;
    } road;
    struct {
        Slot* slot;
    } parking_slot;
    struct {
        Slot* indicator;
    } indicator;
    struct {
        Slot* entry;
    } entry;
    struct {
        Slot* exit;
    } exit;
    struct {
        char unused;
    } ticket_machine;
} CellData;

typedef struct Cell {
    CellType type;
    CellData data;
} Cell;
