#include "game.h"

#include <assert.h>
#include <ncurses.h>
#include <stdlib.h>

#include "../interface/layout_utils.h"
#include "../interface/screen_list.h"
#include "../interface/screens/error_term_size_screen.h"
#include "../interface/screens/game_screen.h"
#include "../interface/screens/welcome_screen.h"

void switch_game_screen(Game* game, ScreenKind next_screen);
void handle_global_input(Game* game, Action* action, int ch);

void start_game(Game* game) {
    game->current_screen = malloc(sizeof(ParkTuiScreen));
    init_screen(game->current_screen, SCREEN_NONE, NULL, NULL, NULL, NULL, NULL);
    game->previous_screen_kind = SCREEN_NONE;
    getmaxyx(stdscr, game->term_y, game->term_x);

    if (game->term_x < SCREEN_WIDTH || game->term_y < SCREEN_HEIGHT) {
        switch_game_screen(game, SCREEN_ERROR_TERM_SIZE);
        game->previous_screen_kind = SCREEN_WELCOME;
    } else {
        switch_game_screen(game, SCREEN_WELCOME);
    }

    initial_draw_screen(game->current_screen);

    Action action;
    int input_ch;
    while ((input_ch = getch())) {
        handle_global_input(game, &action, input_ch);

        // Term size error screen overrides the global input handler
        if (action.tag == ACTION_NOOP ||
            game->current_screen->screen_kind == SCREEN_ERROR_TERM_SIZE) {
            game->current_screen->handle_input(game->current_screen->screen_ptr, &action, input_ch);
        }

        if (action.tag == ACTION_QUIT) {
            break;
        }

        switch (action.tag) {
            case ACTION_CHANGE_SCREEN:
                switch (action.data.change_screen.screen) {
                    // Special cases
                    case SCREEN_CURRENT:
                        switch_game_screen(game, SCREEN_CURRENT);
                        break;
                    case SCREEN_NONE:
                    case SCREEN_LAST_SELECTED:
                        switch_game_screen(game, game->previous_screen_kind);
                        break;
                    // Regular cases
                    case SCREEN_GAME:
                        switch_game_screen(game, SCREEN_GAME);
                        break;
                    case SCREEN_ERROR_TERM_SIZE:;
                        switch_game_screen(game, SCREEN_ERROR_TERM_SIZE);
                        break;
                    case SCREEN_WELCOME:
                        switch_game_screen(game, SCREEN_WELCOME);
                        break;
                }
                initial_draw_screen(game->current_screen);
                break;
            case ACTION_NOOP:
                break;
            case ACTION_QUIT:
                assert(false);
                break;
        }

        refresh_draw_screen(game->current_screen);
    }
}

void cleanup_game(Game* game) {
    assert(game != NULL);
    assert(game->current_screen != NULL);
    assert(game->current_screen->screen_ptr != NULL);

    game->current_screen->cleanup_screen(game->current_screen->screen_ptr);
    free(game->current_screen->screen_ptr);
    free(game->current_screen);
}

void switch_game_screen(Game* game, ScreenKind next_screen) {
    ScreenKind current_screen_kind = game->current_screen->screen_kind;
    if (game->current_screen->screen_ptr != NULL) {
        game->current_screen->cleanup_screen(game->current_screen->screen_ptr);
        free(game->current_screen->screen_ptr);

        init_screen(game->current_screen, current_screen_kind, NULL, NULL, NULL, NULL, NULL);
    }

    int centered_x, centered_y;
    switch (next_screen) {
        // Special cases
        case SCREEN_CURRENT:
            return switch_game_screen(game, current_screen_kind);
        case SCREEN_NONE:
            assert(false);
        case SCREEN_LAST_SELECTED:
            assert(game->previous_screen_kind != SCREEN_LAST_SELECTED);
            return switch_game_screen(game, game->previous_screen_kind);
        // Regular cases
        case SCREEN_GAME:
            centered_x = get_centered_offset(game->term_x, SCREEN_WIDTH);
            centered_y = get_centered_offset(game->term_y, SCREEN_HEIGHT);

            GameScreen* game_screen = malloc(sizeof(GameScreen));
            if (game_screen == NULL) {
                fprintf(stderr, "Failed to allocate memory for game screen\n");
                exit(EXIT_FAILURE);
            }

            static const char* top_bar_values[] = { "1", "2", "3", "4" };
            init_game_screen(
              game_screen, top_bar_values, SCREEN_WIDTH, SCREEN_HEIGHT, centered_x, centered_y);

            init_screen(game->current_screen,
                        SCREEN_GAME,
                        game_screen,
                        cleanup_game_screen,
                        initital_draw_game_screen,
                        refresh_draw_game_screen,
                        handle_game_screen_input);
            break;
        case SCREEN_WELCOME:
            centered_x = get_centered_offset(game->term_x, SCREEN_WIDTH);
            centered_y = get_centered_offset(game->term_y, SCREEN_HEIGHT);

            WelcomeScreen* welcome_screen = malloc(sizeof(WelcomeScreen));
            if (welcome_screen == NULL) {
                fprintf(stderr, "Failed to allocate memory for welcome screen\n");
                exit(EXIT_FAILURE);
            }

            init_welcome_screen(
              welcome_screen, SCREEN_WIDTH, SCREEN_HEIGHT, centered_x, centered_y);

            init_screen(game->current_screen,
                        SCREEN_WELCOME,
                        welcome_screen,
                        cleanup_welcome_screen,
                        initital_draw_welcome_screen,
                        refresh_draw_welcome_screen,
                        handle_welcome_screen_input);
            break;
        case SCREEN_ERROR_TERM_SIZE:;
            ErrorTermSizeScreen* error_term_size_screen = malloc(sizeof(ErrorTermSizeScreen));
            if (error_term_size_screen == NULL) {
                fprintf(stderr, "Failed to allocate memory for error term size screen\n");
                exit(EXIT_FAILURE);
            }

            init_error_term_size_screen(
              error_term_size_screen, SCREEN_WIDTH, SCREEN_HEIGHT, &game->term_x, &game->term_y);

            init_screen(game->current_screen,
                        SCREEN_ERROR_TERM_SIZE,
                        error_term_size_screen,
                        cleanup_error_term_size_screen,
                        initital_draw_error_term_size_screen,
                        refresh_draw_error_term_size_screen,
                        handle_error_term_size_screen_input);
            break;
    }

    if (game->previous_screen_kind == SCREEN_NONE) {
        game->previous_screen_kind = current_screen_kind;
    } else if (game->previous_screen_kind == next_screen) {
        // Do nothing
    } else {
        game->previous_screen_kind = current_screen_kind;
    }
}

void handle_global_input(Game* game, Action* action, int ch) {
    action->tag = ACTION_NOOP;
    switch (ch) {
        case KEY_RESIZE:
            getmaxyx(stdscr, game->term_y, game->term_x);
            action->tag = ACTION_CHANGE_SCREEN;
            if (game->term_x < SCREEN_WIDTH || game->term_y < SCREEN_HEIGHT) {
                action->data.change_screen.screen = SCREEN_ERROR_TERM_SIZE;
            } else {
                action->data.change_screen.screen = SCREEN_CURRENT;
            }
            break;
        default:
            break;
    }
}
