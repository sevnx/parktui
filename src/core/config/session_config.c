#include "session_config.h"
#include <assert.h>
#include <stdbool.h>

void session_config_init(SessionConfig* session_config, Level level, Map* selected_map) {
    assert(session_config != NULL);
    assert(level >= LEVEL_NORMAL && level <= LEVEL_DIFFICULT);

    session_config->level = level;
    session_config->selected_map = selected_map;
}
