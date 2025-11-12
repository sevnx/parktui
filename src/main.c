#include "core/game/game.h"
#include "lib/logger/logger.h"
#include "lib/ui/terminal.h"

int main() {
    if (init_logger() != 0) {
        return 1;
    }

    setup_ncurses();

    game_run();

    cleanup_ncurses();
    close_logger();
    return 0;
}
