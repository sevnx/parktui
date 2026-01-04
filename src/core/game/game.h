#pragma once

#include "lib/alloc/arena.h"

// 1MB (Required as this arena is used for storing the map)
#define GAME_ARENA_CAPACITY 1024 * 1024
// 64KB (Required as this arena is used for storing the session data)
#define SESSION_ARENA_CAPACITY 1024 * 64
// 4KB (Required as this arena is used for storing the UI data)
#define UI_ARENA_CAPACITY 1024 * 4
// 4KB (Required as this arena is used for storing the state of the FSM)
#define STATE_ARENA_CAPACITY 1024 * 4
// 10KB (Required as this arena is used for doing calculations for the frame)
#define FRAME_ARENA_CAPACITY 1024 * 10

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
