#pragma once
#include "../direction.h"
#include "parking_slot.h"

typedef enum {
    WALL,
    ROAD,
    PARKIN_SLOT,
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
        int directionCount;
    } road;
    struct {
        ParkingSlot* slot;
    } parking_slot;
    struct {
        ParkingSlot* indicator;
    } indicator;
    struct {
        // todo data of entry
    } entry;
    struct {
        // todo data of exit
    } exit;
    struct {
        char unused;
    } ticket_machine;
} CellData;

typedef struct Cell {
    CellType type;
    CellData data;
} Cell;
