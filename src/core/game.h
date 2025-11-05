#pragma once

#include "config.h"
#include "core/ui/ui_handler.h"
#include "lib/alloc/arena.h"
#include "parking.h"

#define GAME_ARENA_CAPACITY 1024 * 1024
#define UI_ARENA_CAPACITY 1024 * 1024
#define FRAME_ARENA_CAPACITY 1024 * 4

typedef struct {
    Arena* game_arena;
    Arena* ui_arena;
    Arena* frame_arena;
} GameMemory;

typedef struct {
    GameConfig config;
    GameMemory memory;
    UIHandler ui_handler;
    // TODO: Move this to a session state or similar
    int counter;
    double satisfaction;
    double balance;
    Parking parking;
} Game;

void game_init(Game* game);

void game_start(Game* game);

void game_cleanup(Game* game);
