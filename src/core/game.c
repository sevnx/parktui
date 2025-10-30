#include "game.h"

#include <assert.h>
#include <ncurses.h>
#include <stdlib.h>
#include <unistd.h>

#include "lib/logger/logger.h"
#include "lib/ui/layout_utils.h"
#include "lib/time/instant.h"
#include "lib/time/constants.h"
#include "core/ui/views/error_view.h"
#include "core/ui/views/game_view.h"
#include "core/ui/views/welcome_view.h"
#include "core/action.h"

typedef enum {
    GAME_LOOP_QUIT,
    GAME_LOOP_CONTINUE,
} GameLoopStatus;

void game_screen_switch(Game* game, ViewKind next_screen);
void game_handle_global_input(Game* game, Action* action, int ch);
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

    view_stack_init(&game->view_stack);

    game->config = DEFAULT_GAME_CONFIG;
    game->term_size = (Size){ .width = 0, .height = 0 };
    game->counter = 0;
    // TODO: Move initialization to configuration
    game->balance = 1000.0;
    game->satisfaction = 0.5;

    wtimeout(stdscr, MS_PER_SEC / game->config.frames_per_second);
}

void game_start(Game* game) {
    getmaxyx(stdscr, game->term_size.height, game->term_size.width);

    game_screen_switch(game, SCREEN_WELCOME);

    if (!size_can_fit_in(game->term_size, SCREEN_SIZE)) {
        game_screen_switch(game, SCREEN_ERROR_TERM_SIZE);
    }

    view_draw(game->memory.ui_arena, view_stack_get_current_view(&game->view_stack), game->term_size);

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

        ParkTuiView* current = view_stack_get_current_view(&game->view_stack);
        if (current->needs_redraw) {
            view_refresh(game->memory.ui_arena, current);
            current->needs_redraw = false;
        }
    }
}

GameLoopStatus game_process_input(Game* game, int ch) {
    Action action = { .tag = ACTION_NOOP };
    game_handle_global_input(game, &action, ch);

    // If global handler didn't set an action, let current screen handle the input
    ParkTuiView* current = view_stack_get_current_view(&game->view_stack);
    if (action.tag == ACTION_NOOP) {
        current->view_handle_input(current->view_ptr, &action, &current->needs_redraw, ch);
    }

    switch (action.tag) {
        case ACTION_RESIZE_SCREEN:
            view_stack_resize_current(&game->view_stack, game->memory.ui_arena, game->term_size);
            view_draw(game->memory.ui_arena, current, SCREEN_SIZE);
            break;
        case ACTION_POP_OVERLAY:
            game_pop_overlay(game);
            current = view_stack_get_current_view(&game->view_stack);
            view_draw(game->memory.ui_arena, current, SCREEN_SIZE);
            break;
        case ACTION_CHANGE_SCREEN:
            if (action.data.change_screen.screen == SCREEN_NONE) {
                fprintf(stderr, "Invalid screen change: SCREEN_NONE\n");
                exit(EXIT_FAILURE);
            }

            game_screen_switch(game, action.data.change_screen.screen);
            view_draw(game->memory.ui_arena, current, SCREEN_SIZE);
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
    ParkTuiView* current = view_stack_get_current_view(&game->view_stack);
    if (current->screen_kind == SCREEN_GAME) {
        game->counter++;
        current->needs_redraw = true;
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
            view_stack_set_base(&game->view_stack,
                                game->memory.ui_arena,
                                next_screen,
                                game_view,
                                game_view_cleanup_windows,
                                game_view_init_windows,
                                game_view_draw,
                                game_view_refresh,
                                game_view_handle_input);

            game_view_init_windows(game_view, game->memory.ui_arena, game->term_size);
            break;
        case SCREEN_WELCOME:;
            WelcomeView* welcome_screen = arena_alloc(game->memory.ui_arena, sizeof(WelcomeView));
            if (welcome_screen == NULL) {
                fprintf(stderr, "Failed to allocate welcome screen\n");
                exit(EXIT_FAILURE);
            }

            welcome_view_init_data(welcome_screen);

            view_stack_set_base(&game->view_stack,
                                game->memory.ui_arena,
                                next_screen,
                                welcome_screen,
                                welcome_view_cleanup_windows,
                                welcome_view_init_windows,
                                welcome_view_draw,
                                welcome_view_refresh,
                                welcome_view_handle_input);

            welcome_view_init_windows(welcome_screen, game->memory.ui_arena, game->term_size);
            break;
        case SCREEN_ERROR_TERM_SIZE:;
            // We need to pop the previous screen if it is the error term size screen
            if (view_stack_get_current_view(&game->view_stack)->screen_kind == SCREEN_ERROR_TERM_SIZE) {
                game_pop_overlay(game);
            }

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
            error_view_init_data(error_term_size_screen, message);

            view_stack_push_overlay(&game->view_stack,
                                    game->memory.ui_arena,
                                    next_screen,
                                    error_term_size_screen,
                                    error_view_cleanup_windows,
                                    error_view_init_windows,
                                    error_view_draw,
                                    error_view_refresh,
                                    error_view_handle_input);

            error_view_init_windows(error_term_size_screen, game->memory.ui_arena, game->term_size);
            break;
    }
}

void game_pop_overlay(Game* game) {
    view_stack_pop_overlay(&game->view_stack, game->memory.ui_arena);
}

void game_handle_global_input(Game* game, Action* action, int ch) {
    action->tag = ACTION_NOOP;
    ParkTuiView* current = view_stack_get_current_view(&game->view_stack);
    switch (ch) {
        case KEY_RESIZE:
            LOG_INFO("Resizing screen, old size: %dx%d", game->term_size.width, game->term_size.height);
            getmaxyx(stdscr, game->term_size.height, game->term_size.width);
            LOG_INFO("New size: %dx%d", game->term_size.width, game->term_size.height);
            if (size_can_fit_in(game->term_size, SCREEN_SIZE)) {
                if (current->screen_kind == SCREEN_ERROR_TERM_SIZE) {
                    action->tag = ACTION_POP_OVERLAY;
                } else {
                    action->tag = ACTION_RESIZE_SCREEN;
                }
            } else {
                action->tag = ACTION_CHANGE_SCREEN;
                action->data.change_screen.screen = SCREEN_ERROR_TERM_SIZE;
            }
            break;
        default:
            break;
    }
}

void game_cleanup(Game* game) {
    assert(game != NULL);
    assert(view_stack_get_current_view(&game->view_stack)->view_ptr != NULL);
    
    view_stack_cleanup(&game->view_stack);
    arena_free(game->memory.ui_arena);
    arena_free(game->memory.game_arena);
}
