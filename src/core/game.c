#include "game.h"
#include "../interface/error_term_size_screen.h"
#include "../interface/game_screen.h"
#include "../interface/screen_list.h"
#include <assert.h>
#include <ncurses.h>
#include <stdlib.h>

int get_centered_offset(int total, int required)
{
	assert(total >= required);
	return (total - required) / 2;
}

void switch_game_screen(Game *game, ScreenKind next_screen)
{
	ScreenKind current_screen_kind = game->current_screen->screen_kind;
	if (game->current_screen->screen_ptr != NULL) {
		game->current_screen->cleanup_screen(
			game->current_screen->screen_ptr);
		free(game->current_screen->screen_ptr);
		game->current_screen->screen_ptr = NULL;
		game->current_screen->screen_kind = SCREEN_NONE;
		game->current_screen->cleanup_screen = NULL;
		game->current_screen->draw_screen = NULL;
		game->current_screen->handle_input = NULL;
	}

	int centered_x, centered_y;
	getmaxyx(stdscr, game->term_y, game->term_x);

	switch (next_screen) {
	case SCREEN_CURRENT:
		return switch_game_screen(game, current_screen_kind);
		break;
	case SCREEN_NONE:
		assert(false);
		break;
	case SCREEN_GAME:
		centered_x = get_centered_offset(game->term_x, SCREEN_WIDTH);
		centered_y = get_centered_offset(game->term_y, SCREEN_HEIGHT);

		GameScreen *game_screen = malloc(sizeof(GameScreen));
		static const char *top_bar_values[] = { "1", "2", "3", "4" };
		init_game_screen(game_screen, top_bar_values, SCREEN_WIDTH,
				 SCREEN_HEIGHT, centered_x, centered_y);

		game->current_screen->screen_ptr = game_screen;
		game->current_screen->draw_screen = draw_game_screen;
		game->current_screen->handle_input = handle_game_screen_input;
		game->current_screen->cleanup_screen = cleanup_game_screen;
		game->current_screen->screen_kind = SCREEN_GAME;
		
		break;
	case SCREEN_LAST_SELECTED:
		centered_x = get_centered_offset(game->term_x, SCREEN_WIDTH);
		centered_y = get_centered_offset(game->term_y, SCREEN_HEIGHT);

		assert(game->previous_screen_kind != SCREEN_LAST_SELECTED);

		return switch_game_screen(game, game->previous_screen_kind);

		break;
	case SCREEN_ERROR_TERM_SIZE:;
		ErrorTermSizeScreen *error_term_size_screen =
			malloc(sizeof(ErrorTermSizeScreen));
		init_error_term_size_screen(error_term_size_screen,
					    SCREEN_WIDTH, SCREEN_HEIGHT,
					    game->term_x, game->term_y);

		game->current_screen->screen_ptr = error_term_size_screen;
		game->current_screen->draw_screen = draw_error_term_size_screen;
		game->current_screen->handle_input =
			handle_error_term_size_screen_input;
		game->current_screen->cleanup_screen =
			cleanup_error_term_size_screen;
		game->current_screen->screen_kind = SCREEN_ERROR_TERM_SIZE;
		break;
	}

	// Handle cleanup of the previous screen
	if (game->previous_screen_kind == SCREEN_NONE) {
		game->previous_screen_kind = current_screen_kind;
	} else if (game->previous_screen_kind == next_screen) {
		// Do nothing
	} else {
		game->previous_screen_kind = current_screen_kind;
	}

	game->current_screen->draw_screen(game->current_screen->screen_ptr);
	refresh();
}

Action handle_global_input(Game *game, int ch)
{
	Action action;
	action.tag = ACTION_NOOP;
	switch (ch) {
	case KEY_RESIZE:;
		getmaxyx(stdscr, game->term_y, game->term_x);
		action.tag = ACTION_CHANGE_SCREEN;
		if (game->term_x < SCREEN_WIDTH ||
		    game->term_y < SCREEN_HEIGHT) {
			action.data.change_screen.screen =
				SCREEN_ERROR_TERM_SIZE;
		} else {
			action.data.change_screen.screen = SCREEN_CURRENT;
		}
		break;
	default:
		break;
	}
	return action;
}

void start_game(Game *game)
{
	game->current_screen = malloc(sizeof(ParkTuiScreen));
	game->current_screen->screen_kind = SCREEN_NONE;
	game->current_screen->screen_ptr = NULL;
	game->current_screen->cleanup_screen = NULL;
	game->current_screen->draw_screen = NULL;
	game->current_screen->handle_input = NULL;
	game->previous_screen_kind = SCREEN_NONE;
	getmaxyx(stdscr, game->term_y, game->term_x);

	if (game->term_x < SCREEN_WIDTH || game->term_y < SCREEN_HEIGHT) {
		switch_game_screen(game, SCREEN_ERROR_TERM_SIZE);
		game->previous_screen_kind = SCREEN_GAME;
	} else {
		switch_game_screen(game, SCREEN_GAME);
	}

	game->current_screen->draw_screen(game->current_screen->screen_ptr);

	int input_ch;
	while ((input_ch = getch()) != 'q') {
		Action action = handle_global_input(game, input_ch);

		if (action.tag == ACTION_NOOP ||
		    game->current_screen->screen_kind ==
			    SCREEN_ERROR_TERM_SIZE) {
			action = game->current_screen->handle_input(
				game->current_screen->screen_ptr, input_ch);
		}

		switch (action.tag) {
		case ACTION_CHANGE_SCREEN:
			switch (action.data.change_screen.screen) {
			case SCREEN_CURRENT:
				switch_game_screen(game, SCREEN_CURRENT);
				break;
			case SCREEN_NONE:
				assert(false);
				break;
			case SCREEN_GAME:
				// This actually should never happen, it is the default screen and as such we don't want to switch to it
				assert(false);
				break;
			case SCREEN_LAST_SELECTED:
				switch_game_screen(game,
						   game->previous_screen_kind);
				break;
			case SCREEN_ERROR_TERM_SIZE:;
				switch_game_screen(game,
						   SCREEN_ERROR_TERM_SIZE);
				break;
			}
		case ACTION_NOOP:
			break;
		}

		game->current_screen->draw_screen(
			game->current_screen->screen_ptr);
	}
}

void cleanup_game(Game *game)
{
	free(game->current_screen);
}
