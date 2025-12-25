#pragma once

#include "lib/alloc/arena.h"

#define GAME_ARENA_CAPACITY 1024 * 1024
#define SESSION_ARENA_CAPACITY 1024 * 1024
#define UI_ARENA_CAPACITY 1024 * 1024
#define STATE_ARENA_CAPACITY 1024 * 1024
#define FRAME_ARENA_CAPACITY 1024 * 4

typedef struct {
    Arena* game;
    Arena* session;
    Arena* ui;
    Arena* frame;
    Arena* fsm_state;
} GameArenas;

void game_arenas_init(GameArenas* memory);
void game_arenas_cleanup(GameArenas* memory);

void game_run();
