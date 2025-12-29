#pragma once

#include "direction.h"
#include "slot.h"

typedef enum {
    DECORATION_EMPTY,
    DECORATION_FLOWER,
} DecorationType;

typedef enum {
    DECORATION,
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
        DecorationType decoration;
    } decoration;
    struct {
        char unused;
    } wall;
    struct {
        Direction direction;
        int16_t occupied_by;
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

bool cell_equals(Cell* cell1, Cell* cell2);

/** Checks if we can move into a specific cell (i.e. if the cell is not occupied) */
bool cell_can_move_into(Cell* cell, int16_t vehicle_id);

/** Checks if a move from one cell type to another cell type is valid */
bool cell_type_can_move_from_to(CellType from, CellType to);

bool can_move_between_roads(Direction road_from, Direction road_to);

bool can_move_from_cardinal_to_direction(CardinalDirection from, Direction to);
