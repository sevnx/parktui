#pragma once
#include "direction.h"
#include "slot.h"

typedef enum {
    WALL,
    ROAD,
    PARKING_SLOT,
    PARKING_SLOT_INDICATOR,
    ENTRY,
    EXIT,
    BARRIER,
    TICKET_MACHINE,
} CellType;

typedef union {
    struct {
        char unused;
    } wall;
    struct {
        Direction direction;
        bool occupied;
    } road;
    struct {
        ParkingSlot* parking_slot;
    } parking_slot;
    struct {
        ParkingSlot* indicator;
    } indicator;
    struct {
        EntryExitSlot* entry;
    } entry;
    struct {
        EntryExitSlot* exit;
    } exit;
    struct {
        EntryExitSlot* barrier;
    } barrier;
    struct {
        char unused;
    } ticket_machine;
} CellData;

typedef struct Cell {
    CellType type;
    CellData data;
} Cell;

typedef struct {
    Cell* from;
    Cell* to;
} CellPair;

bool cell_equals(Cell* cell1, Cell* cell2);

bool cell_can_move_from_to(Cell* from, Cell* to);

bool cell_type_is_traversable(CellType type);

bool can_move_from_cardinal_to_cardinal(CardinalDirection from, CardinalDirection to);

bool can_move_from_cardinal_to_direction(CardinalDirection from, Direction to);
