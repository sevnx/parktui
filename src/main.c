#include "core/game.h"
#include "interface/terminal.h"

int main()
{
	setup_ncurses();
	setup_termcolor();

	Game game;
	start_game(&game);
	cleanup_game(&game);

	cleanup_ncurses();
	return 0;
}