#include "core/game.h"
#include "lib/logger/logger.h"
#include "lib/ui/terminal.h"

int main() {
    if (init_logger() != 0) {
        return 1;
    }

    setup_ncurses();

    Game game;
    game_init(&game);
    game_start(&game);
    game_cleanup(&game);

    cleanup_ncurses();
    close_logger();
    return 0;
}
