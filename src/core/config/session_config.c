#include "session_config.h"
#include <assert.h>
#include <stdbool.h>
#include <stdlib.h>

void session_config_init_from_level(SessionConfig* session_config, Level level) {
    assert(session_config != NULL);

    switch (level) {
        case LEVEL_NORMAL:
            session_config->starting_balance = 5000;
            session_config->starting_satisfaction = 0.5;
            break;
        case LEVEL_NIGHTMARE:
            session_config->starting_balance = 2000;
            session_config->starting_satisfaction = 0.5;
            break;
        case LEVEL_HELL:
            session_config->starting_balance = 1000;
            session_config->starting_satisfaction = 0.5;
            break;
        case LEVEL_DEATH_SENTENCE:
            session_config->starting_balance = 0;
            session_config->starting_satisfaction = 0.5;
            break;
        case LEVEL_NONE:
        default:
            assert(false);
    }
}
