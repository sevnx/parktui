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
    BARRIER,
    TICKET_MACHINE,
} CellType;

typedef union {
    struct {
        char unused;
    } wall;
    struct {
        Direction direction;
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
