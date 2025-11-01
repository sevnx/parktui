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
        ParkingSlot* parkingSlot;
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
