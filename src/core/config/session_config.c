#include "session_config.h"
#include <assert.h>
#include <stdbool.h>

const SessionModifiers SESSION_MODIFIERS_BY_LEVEL[LEVEL_COUNT] = {
    [LEVEL_NORMAL] = {
        .base_spawn_rate = 0.01,
        .frames_to_open_barrier = 5,
        .hourly_rate = 5.0,
        .prestige = 0.2,
        .attractiveness = 0.4,
        .satisfaction = 0.7,
        .satisfaction_daily_change = -0.02,
        .balance = 2000.0,
        .daily_expenses = 150.0,
        .random_event_occurrence_probability = 0.0
    },
    [LEVEL_BUSY] = {
        .base_spawn_rate = 0.04,
        .frames_to_open_barrier = 2,
        .hourly_rate = 4.0,
        .prestige = 0.6,
        .attractiveness = 0.5,
        .satisfaction = 0.5,
        .satisfaction_daily_change = -0.02,
        .balance = 1000.0,
        .daily_expenses = 200.0,
        .random_event_occurrence_probability = 0.0,
    },
    [LEVEL_DIFFICULT] = {
        .base_spawn_rate = 0.02,
        .frames_to_open_barrier = 20,
        .hourly_rate = 4.0,
        .prestige = 0.1,
        .attractiveness = 0.2,
        .satisfaction = 0.5,
        .satisfaction_daily_change = -0.04,
        .balance = 100.0,
        .daily_expenses = 5000.0,
        .random_event_occurrence_probability = 0.0,
    },
};

void session_config_init(SessionConfig* session_config, Level level, Map* selected_map) {
    assert(session_config != NULL);
    assert(level >= LEVEL_NORMAL && level <= LEVEL_DIFFICULT);

    session_config->base_modifiers = SESSION_MODIFIERS_BY_LEVEL[level];
    session_config->selected_map = selected_map;
}
