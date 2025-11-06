#include "game.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include "core/config/game_config.h"
#include "core/fsm.h"
#include "core/ui/ui_handler.h"
#include "lib/time/instant.h"

// TODO : place this in configuration
static const char* MAP_PATH = "resources/maps/default_map.txt";

void game_init(Game* game) {
    game->memory.ui_arena = arena_new(UI_ARENA_CAPACITY);
    if (game->memory.ui_arena == NULL) {
        fprintf(stderr, "Failed to allocate UI arena\n");
        exit(EXIT_FAILURE);
    }
    game->memory.game_arena = arena_new(GAME_ARENA_CAPACITY);
    if (game->memory.game_arena == NULL) {
        fprintf(stderr, "Failed to allocate game arena\n");
        exit(EXIT_FAILURE);
    }
    game->memory.frame_arena = arena_new(FRAME_ARENA_CAPACITY);
    if (game->memory.frame_arena == NULL) {
        fprintf(stderr, "Failed to allocate frame arena\n");
        exit(EXIT_FAILURE);
    }

    init_parking(game->memory.game_arena, &game->parking, MAP_PATH);
    GameConfig config = DEFAULT_GAME_CONFIG;
    ui_init(
      &game->ui_handler, game->memory.ui_arena, game->memory.frame_arena, config.frames_per_second);
}

void game_start(Game* game) {
    Arena* arena = arena_new(FSM_ARENA_CAPACITY);
    if (arena == NULL) {
        fprintf(stderr, "Failed to allocate arena\n");
        exit(EXIT_FAILURE);
    }

    FSM fsm;
    fsm_init(&fsm, arena, game, STATE_CONFIGURING);
    fsm_infinite_loop(&fsm);
    arena_free(arena);
}

void game_cleanup(Game* game) {
    assert(game != NULL);
    assert(ui_get_current_kind(&game->ui_handler) != SCREEN_NONE);

    ui_cleanup(&game->ui_handler);
    arena_free(game->memory.ui_arena);
    arena_free(game->memory.game_arena);
    arena_free(game->memory.frame_arena);
}
