#pragma once

#include "lib/alloc/arena.h"
#include "lib/coords/size.h"
#include "ui/view_stack.h"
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
    Size term_size;
    ViewStack view_stack;
    int counter;
    double satisfaction;
    double balance;
} Game;

void game_init(Game* game);

void game_start(Game* game);

void game_cleanup(Game* game);
