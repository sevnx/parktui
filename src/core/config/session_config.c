#include "session_config.h"
#include <assert.h>
#include <stdbool.h>

static const SessionConfig DEFAULT_SESSION_CONFIG[LEVEL_COUNT] = {
    [LEVEL_NORMAL] = {
        .starting_balance = 5000,
        .starting_satisfaction = 0.5,
        .barrier_frame_to_open = 10,
        .random_event_occurrence_probability = 0.00,
    },
    [LEVEL_NIGHTMARE] = {
        .starting_balance = 2000,
        .starting_satisfaction = 0.5,
        .barrier_frame_to_open = 20,
        .random_event_occurrence_probability = 0.03,
    },
    [LEVEL_HELL] = {
        .starting_balance = 1000,
        .starting_satisfaction = 0.5,
        .barrier_frame_to_open = 40,
        .random_event_occurrence_probability = 0.05,
    },
    [LEVEL_DEATH_SENTENCE] = {
        .starting_balance = 0,
        .starting_satisfaction = 0.5,
        .barrier_frame_to_open = 80,
        .random_event_occurrence_probability = 0.1,
    },
};

void session_config_init_from_level(SessionConfig* session_config, Level level) {
    assert(session_config != NULL);
    *session_config = DEFAULT_SESSION_CONFIG[level];
}
