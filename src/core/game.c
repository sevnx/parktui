#include "game.h"

#include <assert.h>
#include <ncurses.h>
#include <stdlib.h>
#include <unistd.h>

#include "action.h"
#include "logger/logger.h"
#include "time/constants.h"
#include "time/instant.h"
#include "ui/layout_utils.h"
#include "views/error_view.h"
#include "views/game_view.h"
#include "views/list.h"
#include "views/welcome_view.h"

typedef enum {
    GAME_LOOP_QUIT,
    GAME_LOOP_CONTINUE,
} GameLoopStatus;

void game_screen_switch(Game* game, ViewKind next_screen);
void game_handle_global_input(Game* game, Action* action, int ch);
void game_run_loop(Game* game);
void game_process_frame(Game* game);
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

    game->current = arena_alloc(game->memory.game_arena, sizeof(ParkTuiView));
    if (game->current == NULL) {
        fprintf(stderr, "Failed to allocate current view\n");
        exit(EXIT_FAILURE);
    }

    view_init(game->current, SCREEN_NONE, NULL, NULL, NULL, NULL, NULL);
    game->config = DEFAULT_GAME_CONFIG;
    game->previous_kind = SCREEN_NONE;
    game->term_size = (Size){ .width = 0, .height = 0 };
    game->counter = 0;
    // TODO: Move initialization to configuration
    game->balance = 1000.0;
    game->satisfaction = 0.5;
    wtimeout(stdscr, MS_PER_SEC / game->config.frames_per_second);
}

void game_start(Game* game) {
    getmaxyx(stdscr, game->term_size.height, game->term_size.width);

    if (!size_can_fit_in(game->term_size, SCREEN_SIZE)) {
        game_screen_switch(game, SCREEN_ERROR_TERM_SIZE);
        game->previous_kind = SCREEN_WELCOME;
    } else {
        game_screen_switch(game, SCREEN_WELCOME);
    }

    view_draw(game->memory.ui_arena, game->current);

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

        if (game->current->needs_redraw) {
            view_redraw(game->memory.ui_arena, game->current);
            game->current->needs_redraw = false;
        }
    }
}

GameLoopStatus game_process_input(Game* game, int ch) {
    Action action = { .tag = ACTION_NOOP };
    game_handle_global_input(game, &action, ch);

    // If global handler didn't set an action, let current screen handle the input
    if (action.tag == ACTION_NOOP) {
        game->current->handle_input(
          game->current->view_ptr, &action, &game->current->needs_redraw, ch);
    }

    switch (action.tag) {
        case ACTION_CHANGE_SCREEN:
            if (action.data.change_screen.screen == SCREEN_NONE) {
                fprintf(stderr, "Invalid screen change: SCREEN_NONE\n");
                exit(EXIT_FAILURE);
            }

            game_screen_switch(game, action.data.change_screen.screen);
            view_draw(game->memory.ui_arena, game->current);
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
    if (game->current->screen_kind == SCREEN_GAME) {
        game->counter++;
        game->current->needs_redraw = true;
    }
    LOG_INFO("Frame processed");
}

void game_screen_switch(Game* game, ViewKind next_screen) {
    // Cleanup current screen
    if (game->current->view_ptr != NULL) {
        view_cleanup(game->current);
        arena_clear(game->memory.ui_arena);
    }

    if (game->current->screen_kind != next_screen) {
        game->previous_kind = game->current->screen_kind;
    }

    switch (next_screen) {
        // Special cases
        case SCREEN_NONE:
            assert(false);
        // Regular cases
        case SCREEN_GAME:;
            Position game_screen_position = get_centered_position(game->term_size, SCREEN_SIZE);

            GameView* game_screen = arena_alloc(game->memory.ui_arena, sizeof(GameView));
            if (game_screen == NULL) {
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

            game_view_init(game->memory.ui_arena,
                           game_screen,
                           hud_data,
                           &game->counter,
                           SCREEN_SIZE,
                           game_screen_position);

            view_init(game->current,
                      next_screen,
                      game_screen,
                      game_view_cleanup,
                      game_view_draw,
                      game_view_redraw,
                      game_view_handle_input);
            break;
        case SCREEN_WELCOME:;
            Position welcome_screen_position = get_centered_position(game->term_size, SCREEN_SIZE);

            WelcomeView* welcome_screen = arena_alloc(game->memory.ui_arena, sizeof(WelcomeView));
            if (welcome_screen == NULL) {
                fprintf(stderr, "Failed to allocate welcome screen\n");
                exit(EXIT_FAILURE);
            }

            welcome_view_init(
              welcome_screen, game->memory.ui_arena, SCREEN_SIZE, welcome_screen_position);

            view_init(game->current,
                      next_screen,
                      welcome_screen,
                      welcome_view_cleanup,
                      welcome_view_draw,
                      welcome_view_redraw,
                      welcome_view_handle_input);
            break;
        case SCREEN_ERROR_TERM_SIZE:;
            ErrorTermSizeView* error_term_size_screen =
              arena_alloc(game->memory.ui_arena, sizeof(ErrorTermSizeView));
            if (error_term_size_screen == NULL) {
                fprintf(stderr, "Failed to allocate error term size screen\n");
                exit(EXIT_FAILURE);
            }

            char message[ERROR_VIEW_MESSAGE_MAX_LENGTH];
            snprintf(message,
                     ERROR_VIEW_MESSAGE_MAX_LENGTH,
                     "Terminal size (%dx%d) too small. Required size: (%dx%d)",
                     game->term_size.width,
                     game->term_size.height,
                     SCREEN_SIZE.width,
                     SCREEN_SIZE.height);
            error_view_init(
              error_term_size_screen, game->memory.ui_arena, game->term_size, message);

            view_init(game->current,
                      next_screen,
                      error_term_size_screen,
                      error_view_cleanup,
                      error_view_draw,
                      error_view_redraw,
                      error_view_handle_input);
            break;
    }
}

void game_handle_global_input(Game* game, Action* action, int ch) {
    action->tag = ACTION_NOOP;
    switch (ch) {
        case KEY_RESIZE:
            getmaxyx(stdscr, game->term_size.height, game->term_size.width);
            action->tag = ACTION_CHANGE_SCREEN;
            if (size_can_fit_in(game->term_size, SCREEN_SIZE)) {
                if (game->current->screen_kind == SCREEN_ERROR_TERM_SIZE) {
                    assert(game->previous_kind != SCREEN_ERROR_TERM_SIZE);
                    action->data.change_screen.screen = game->previous_kind;
                } else {
                    action->data.change_screen.screen = game->current->screen_kind;
                }
            } else {
                action->data.change_screen.screen = SCREEN_ERROR_TERM_SIZE;
            }
            break;
        default:
            break;
    }
}

void game_cleanup(Game* game) {
    assert(game != NULL);
    assert(game->current != NULL);
    assert(game->current->view_ptr != NULL);

    game->current->cleanup(game->current->view_ptr);
    arena_free(game->memory.ui_arena);
}
