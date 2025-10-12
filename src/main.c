#include "core/game.h"
#include "ui/terminal.h"

int main() {
    setup_ncurses();

    Game game;
    game_init(&game);
    game_start(&game);
    game_cleanup(&game);

    cleanup_ncurses();
    return 0;
}
