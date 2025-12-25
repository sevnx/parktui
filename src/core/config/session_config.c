#include "session_config.h"
#include <assert.h>
#include <stdbool.h>

static const SessionConfig DEFAULT_SESSION_CONFIG[LEVEL_COUNT] = {
    [LEVEL_NORMAL] = {
        .starting_balance = 5000,
        .starting_satisfaction = 0.5,
        .frames_to_open_barrier = 10,
        .random_event_occurrence_probability = 0.00,
        .selected_map = NULL,
    },
    [LEVEL_NIGHTMARE] = {
        .starting_balance = 2000,
        .starting_satisfaction = 0.5,
        .frames_to_open_barrier = 20,
        .random_event_occurrence_probability = 0.03,
        .selected_map = NULL,
    },
    [LEVEL_HELL] = {
        .starting_balance = 1000,
        .starting_satisfaction = 0.5,
        .frames_to_open_barrier = 40,
        .random_event_occurrence_probability = 0.05,
        .selected_map = NULL,
    },
    [LEVEL_DEATH_SENTENCE] = {
        .starting_balance = 0,
        .starting_satisfaction = 0.5,
        .frames_to_open_barrier = 80,
        .random_event_occurrence_probability = 0.1,
        .selected_map = NULL,
    },
};

void session_config_init_from_level(SessionConfig* session_config, Level level, Map* selected_map) {
    assert(session_config != NULL);
    *session_config = DEFAULT_SESSION_CONFIG[level];
    session_config->selected_map = selected_map;
}
