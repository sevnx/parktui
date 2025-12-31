#include "game.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include "core/config/game_config.h"
#include "core/fsm/fsm.h"
#include "core/ui/ui_handler.h"
#include "core/utils/scratch_arena.h"

void game_arenas_init(GameArenas* memory) {
    memory->game = arena_new(GAME_ARENA_CAPACITY);
    if (memory->game == NULL) {
        fprintf(stderr, "Failed to allocate game arena\n");
        exit(EXIT_FAILURE);
    }
    memory->session = arena_new(SESSION_ARENA_CAPACITY);
    if (memory->session == NULL) {
        fprintf(stderr, "Failed to allocate session arena\n");
        exit(EXIT_FAILURE);
    }
    memory->ui = arena_new(UI_ARENA_CAPACITY);
    if (memory->ui == NULL) {
        fprintf(stderr, "Failed to allocate ui arena\n");
        exit(EXIT_FAILURE);
    }
    memory->frame = arena_new(FRAME_ARENA_CAPACITY);
    if (memory->frame == NULL) {
        fprintf(stderr, "Failed to allocate frame arena\n");
        exit(EXIT_FAILURE);
    }
    memory->fsm_state = arena_new(STATE_ARENA_CAPACITY);
    if (memory->fsm_state == NULL) {
        fprintf(stderr, "Failed to allocate state arena\n");
        exit(EXIT_FAILURE);
    }
}

void game_arenas_cleanup(GameArenas* memory) {
    arena_free(memory->game);
    arena_free(memory->session);
    arena_free(memory->ui);
    arena_free(memory->frame);
    arena_free(memory->fsm_state);
}

void game_run() {
    GameArenas memory;
    UIHandler ui_handler;
    FSM fsm;

    game_arenas_init(&memory);
    GameConfig game_config = game_config_load();
    ui_init(&ui_handler, memory.ui, memory.frame, game_config.frames_per_second);

    fsm_init(&fsm, &memory, &ui_handler, game_config, STATE_CONFIGURING);
    fsm_infinite_loop(&fsm);

    ui_cleanup(&ui_handler);
    game_arenas_cleanup(&memory);
}
