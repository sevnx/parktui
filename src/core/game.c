#include "game.h"

#include <assert.h>
#include <ncurses.h>
#include <stdlib.h>

#include "../ui/layout_utils.h"
#include "../views/error_view.h"
#include "../views/game_view.h"
#include "../views/list.h"
#include "../views/welcome_view.h"
#include "action.h"

void game_screen_switch(Game* game, ViewKind next_screen);
void game_handle_global_input(Game* game, Action* action, int ch);

void game_init(Game* game) {
    game->current = malloc(sizeof(ParkTuiView));
    if (game->current == NULL) {
        fprintf(stderr, "Failed to allocate memory for current screen\n");
        exit(EXIT_FAILURE);
    }

    view_init(game->current, SCREEN_NONE, NULL, NULL, NULL, NULL, NULL);

    game->previous_kind = SCREEN_NONE;
    game->term_size = (ParkTuiSize){ .width = 0, .height = 0 };
}

void run_game_loop(Game* game) {
    Action action;
    int input_ch;
    while ((input_ch = getch())) {
        game_handle_global_input(game, &action, input_ch);

        if (action.tag == ACTION_NOOP) {
            game->current->handle_input(
              game->current->view_ptr, &action, &game->current->needs_redraw, input_ch);
        }

        if (action.tag == ACTION_QUIT) {
            break;
        }

        switch (action.tag) {
            case ACTION_CHANGE_SCREEN:
                switch (action.data.change_screen.screen) {
                    // Special cases
                    case SCREEN_NONE:
                        assert(false);
                        break;
                    // Regular cases
                    case SCREEN_GAME:
                        game_screen_switch(game, SCREEN_GAME);
                        break;
                    case SCREEN_ERROR_TERM_SIZE:;
                        game_screen_switch(game, SCREEN_ERROR_TERM_SIZE);
                        break;
                    case SCREEN_WELCOME:
                        game_screen_switch(game, SCREEN_WELCOME);
                        break;
                }
                view_draw(game->current);
                break;
            case ACTION_NOOP:
                break;
            case ACTION_QUIT:
                assert(false);
                break;
        }

        if (game->current->needs_redraw) {
            view_redraw(game->current);
            game->current->needs_redraw = false;
        }
    }
}

void game_start(Game* game) {
    getmaxyx(stdscr, game->term_size.height, game->term_size.width);

    if (!size_can_fit_in(game->term_size, SCREEN_SIZE)) {
        game_screen_switch(game, SCREEN_ERROR_TERM_SIZE);
        game->previous_kind = SCREEN_WELCOME;
    } else {
        game_screen_switch(game, SCREEN_WELCOME);
    }

    view_draw(game->current);

    run_game_loop(game);
}

void game_cleanup(Game* game) {
    assert(game != NULL);
    assert(game->current != NULL);
    assert(game->current->view_ptr != NULL);

    game->current->cleanup(game->current->view_ptr);
    free(game->current->view_ptr);
    free(game->current);
}

void game_screen_switch(Game* game, ViewKind next_screen) {
    // Cleanup current screen
    if (game->current->view_ptr != NULL) {
        game->current->cleanup(game->current->view_ptr);
        free(game->current->view_ptr);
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
            ParkTuiPosition game_screen_position =
              get_centered_position(game->term_size, SCREEN_SIZE);

            GameView* game_screen = malloc(sizeof(GameView));
            if (game_screen == NULL) {
                fprintf(stderr, "Failed to allocate memory for game screen\n");
                exit(EXIT_FAILURE);
            }

            static const char* top_bar_values[] = { "1", "2", "3", "4" };
            game_view_init(game_screen, top_bar_values, SCREEN_SIZE, game_screen_position);

            view_init(game->current,
                      next_screen,
                      game_screen,
                      game_view_cleanup,
                      game_view_draw,
                      game_view_redraw,
                      game_view_handle_input);
            break;
        case SCREEN_WELCOME:;
            ParkTuiPosition welcome_screen_position =
              get_centered_position(game->term_size, SCREEN_SIZE);

            WelcomeView* welcome_screen = malloc(sizeof(WelcomeView));
            if (welcome_screen == NULL) {
                fprintf(stderr, "Failed to allocate memory for welcome screen\n");
                exit(EXIT_FAILURE);
            }

            welcome_view_init(welcome_screen, SCREEN_SIZE, welcome_screen_position);

            view_init(game->current,
                      next_screen,
                      welcome_screen,
                      welcome_view_cleanup,
                      welcome_view_draw,
                      welcome_view_redraw,
                      welcome_view_handle_input);
            break;
        case SCREEN_ERROR_TERM_SIZE:;
            ErrorTermSizeView* error_term_size_screen = malloc(sizeof(ErrorTermSizeView));
            if (error_term_size_screen == NULL) {
                fprintf(stderr, "Failed to allocate memory for error term size screen\n");
                exit(EXIT_FAILURE);
            }

            char message[ERROR_VIEW_MESSAGE_MAX_LENGTH];
            snprintf(message,
                     sizeof(message),
                     "Terminal size (%dx%d) too small. Required size: (%dx%d)",
                     game->term_size.width,
                     game->term_size.height,
                     SCREEN_SIZE.width,
                     SCREEN_SIZE.height);
            error_view_init(error_term_size_screen, message);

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
