#include "core/game.h"
#include "interface/terminal.h"

int main() {
    setup_ncurses();

    Game game;
    init_game(&game);
    start_game(&game);
    cleanup_game(&game);

    cleanup_ncurses();
    return 0;
}
