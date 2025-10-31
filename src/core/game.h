#pragma once

#include "core/ui/ui_handler.h"
#include "lib/alloc/arena.h"
#include "config.h"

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
    int counter;
    double satisfaction;
    double balance;
} Game;

void game_init(Game* game);

void game_start(Game* game);

void game_cleanup(Game* game);
