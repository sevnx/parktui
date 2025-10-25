#pragma once

#include "../alloc/arena.h"
#include "../shared/size.h"
#include "../ui/view.h"
#include "../utils/size.h"
#include "config.h"

#define GAME_ARENA_CAPACITY 1024 * 1024
#define UI_ARENA_CAPACITY 1024 * 1024

typedef struct {
    Arena* game_arena;
    Arena* ui_arena;
} GameMemory;

typedef struct {
    GameConfig config;
    GameMemory memory;
    Size term_size;
    ParkTuiView* current;
    ViewKind previous_kind;
} Game;

void game_init(Game* game);

void game_start(Game* game);

void game_cleanup(Game* game);
