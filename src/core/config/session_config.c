#include "session_config.h"
#include <assert.h>
#include <stdbool.h>

const SessionModifiers SESSION_MODIFIERS_BY_LEVEL[LEVEL_COUNT] = {
    [LEVEL_NORMAL] = {
        .base_spawn_rate = 0.015,
        .frames_to_open_barrier = 50,
        .hourly_rate = 4.5,
        .prestige = 0.0,
        .attractiveness = 0.4,
        .satisfaction = 0.6,
        .satisfaction_daily_change = -0.005,
        .balance = 8000.0,
        .daily_expenses = 1000.0,
        .random_event_occurrence_probability = 0.0
    },
    [LEVEL_BUSY] = {
        .base_spawn_rate = 0.04,
        .frames_to_open_barrier = 30,
        .hourly_rate = 3,
        .prestige = 0.5,
        .attractiveness = 0.6,
        .satisfaction = 0.5,
        .satisfaction_daily_change = -0.005,
        .balance = 10000.0,
        .daily_expenses = 1500.0,
        .random_event_occurrence_probability = 0.0,
    },
    [LEVEL_DIFFICULT] = {
        .base_spawn_rate = 0.01,
        .frames_to_open_barrier = 60,
        .hourly_rate = 3.5,
        .prestige = 0.2,
        .attractiveness = 0.25,
        .satisfaction = 0.45,
        .satisfaction_daily_change = -0.01,
        .balance = 25000.0,
        .daily_expenses = 2500.0,
        .random_event_occurrence_probability = 0.0,
    },
};

void session_config_init(SessionConfig* session_config, Level level, Map* selected_map) {
    assert(session_config != NULL);
    assert(level >= LEVEL_NORMAL && level <= LEVEL_DIFFICULT);

    session_config->base_modifiers = SESSION_MODIFIERS_BY_LEVEL[level];
    session_config->selected_map = selected_map;
}
