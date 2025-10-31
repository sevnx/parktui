#include "game.h"

#include <assert.h>
#include <ncurses.h>
#include <stdlib.h>
#include <unistd.h>

#include "core/action.h"
#include "core/ui/ui_handler.h"
#include "core/ui/views/error_view.h"
#include "core/ui/views/game_view.h"
#include "core/ui/views/welcome_view.h"
#include "lib/logger/logger.h"
#include "lib/time/constants.h"
#include "lib/time/instant.h"
#include "lib/ui/layout_utils.h"

typedef enum {
    GAME_LOOP_QUIT,
    GAME_LOOP_CONTINUE,
} GameLoopStatus;

void game_screen_switch(Game* game, ViewKind next_screen);
void game_run_loop(Game* game);
void game_process_frame(Game* game);
void game_pop_overlay(Game* game);
GameLoopStatus game_process_input(Game* game, int ch);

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

    ui_init(&game->ui_handler, game->memory.ui_arena, game->memory.frame_arena);
    game->config = DEFAULT_GAME_CONFIG;
    game->counter = 0;
    // TODO: Move initialization to configuration
    game->balance = 1000.0;
    game->satisfaction = 0.5;

    wtimeout(stdscr, MS_PER_SEC / game->config.frames_per_second);
}

void game_start(Game* game) {
    Size* term_size = ui_get_mut_term_size(&game->ui_handler);
    getmaxyx(stdscr, term_size->height, term_size->width);

    game_screen_switch(game, SCREEN_WELCOME);

    ui_handle_resize(&game->ui_handler);
    ui_draw(&game->ui_handler);
    
    game_run_loop(game);
}

void game_run_loop(Game* game) {
    int input_ch = ERR;
    Instant last_cycle = instant_now();
    GameLoopStatus running = GAME_LOOP_CONTINUE;
    while (running) {
        input_ch = getch();
        if (input_ch != ERR) {
            Instant current_time = instant_now();
            int64_t elapsed_ms = instant_diff_ms(&current_time, &last_cycle);
            int64_t remaining_ms = MS_PER_SEC / game->config.frames_per_second - elapsed_ms;
            wtimeout(stdscr, remaining_ms > 0 ? remaining_ms : 0);

            running = game_process_input(game, input_ch);
        } else {
            last_cycle = instant_now();
            wtimeout(stdscr, MS_PER_SEC / game->config.frames_per_second);

            game_process_frame(game);
        }

        ui_try_refresh(&game->ui_handler);
    }
}

GameLoopStatus game_process_input(Game* game, int ch) {
    Action action = { .tag = ACTION_NOOP };

    // Resize is currently the only global event that must be handled explicitly by the UI handler
    if (ch == KEY_RESIZE) {
        action.tag = ACTION_HANDLE_RESIZE;
    } else {
        ui_handle_input(&game->ui_handler, &action, ch);
    }

    switch (action.tag) {
        case ACTION_HANDLE_RESIZE:
            ui_handle_resize(&game->ui_handler);
            ui_draw(&game->ui_handler);
            break;
        case ACTION_POP_OVERLAY:
            ui_pop_overlay(&game->ui_handler);
            ui_draw(&game->ui_handler);
            break;
        case ACTION_CHANGE_SCREEN:
            if (action.data.change_screen.screen == SCREEN_NONE) {
                fprintf(stderr, "Invalid screen change: SCREEN_NONE\n");
                exit(EXIT_FAILURE);
            }

            game_screen_switch(game, action.data.change_screen.screen);
            ui_draw(&game->ui_handler);
            break;
        case ACTION_NOOP:
            break;
        case ACTION_QUIT:
            return GAME_LOOP_QUIT;
            break;
    }

    return GAME_LOOP_CONTINUE;
}

void game_process_frame(Game* game) {
    ViewKind current_kind = ui_get_current_kind(&game->ui_handler);
    if (current_kind == SCREEN_GAME) {
        game->counter++;
        ui_request_refresh(&game->ui_handler);
    }
    LOG_INFO("Frame processed");
}

void game_screen_switch(Game* game, ViewKind next_screen) {
    switch (next_screen) {
        // Special cases
        case SCREEN_NONE:
            assert(false);
        // Regular cases
        case SCREEN_GAME:;
            GameView* game_view = arena_alloc(game->memory.ui_arena, sizeof(GameView));
            if (game_view == NULL) {
                fprintf(stderr, "Failed to allocate game screen\n");
                exit(EXIT_FAILURE);
            }

            HUDData* hud_data = arena_alloc(game->memory.ui_arena, sizeof(HUDData));
            // TODO: Add actual data from map
            hud_data->occupied_places = &game->counter;
            hud_data->total_places = &game->counter;
            hud_data->satisfaction = &game->satisfaction;
            hud_data->balance = &game->balance;
            hud_data->time = &game->counter;

            game_view_init_data(game_view, hud_data, &game->counter);
            ui_set_base(&game->ui_handler, game_view, next_screen);

            break;
        case SCREEN_WELCOME:;
            WelcomeView* welcome_screen = arena_alloc(game->memory.ui_arena, sizeof(WelcomeView));
            if (welcome_screen == NULL) {
                fprintf(stderr, "Failed to allocate welcome screen\n");
                exit(EXIT_FAILURE);
            }

            welcome_view_init_data(welcome_screen);
            ui_set_base(&game->ui_handler, welcome_screen, next_screen);

            break;
        default:
            LOG_CRITICAL("Invalid screen switch target: %d", next_screen);
    }
}

void game_cleanup(Game* game) {
    assert(game != NULL);
    assert(ui_get_current_kind(&game->ui_handler) != SCREEN_NONE);

    ui_cleanup(&game->ui_handler);
    arena_free(game->memory.ui_arena);
    arena_free(game->memory.game_arena);
}
