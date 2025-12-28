#include "session_state.h"
#include "core/config/level.h"
#include "core/config/session_config.h"
#include "lib/logger/logger.h"
#include "lib/random/random.h"
#include <assert.h>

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
        .daily_expenses = 1000.0,
        .random_event_occurrence_probability = 0.0,
    },
};

double apply_or_wrap_at_bounds(double value, double min, double max) {
    if (value < min) {
        return min;
    } else if (value > max) {
        return max;
    }
    return value;
}

void session_state_log_modifiers(const SessionState* session_state) {
    LOG_INFO("--------------------------------");
    LOG_INFO("| SESSION MODIFIERS |");
    LOG_INFO("| PRESTIGE - %f |", session_state->modifiers.prestige);
    LOG_INFO("| HOURLY RATE - %f |", session_state->modifiers.hourly_rate);
    LOG_INFO("| SATISFACTION - %f |", session_state->modifiers.satisfaction);
    LOG_INFO("| SATISFACTION DAILY CHANGE - %f |",
             session_state->modifiers.satisfaction_daily_change);
    LOG_INFO("| BALANCE - %f |", session_state->modifiers.balance);
    LOG_INFO("| DAILY EXPENSES - %f |", session_state->modifiers.daily_expenses);
    LOG_INFO("| FRAMES TO OPEN BARRIER - %d |", session_state->modifiers.frames_to_open_barrier);
    LOG_INFO("| RANDOM EVENT OCCURRENCE PROBABILITY - %f |",
             session_state->modifiers.random_event_occurrence_probability);
    LOG_INFO("--------------------------------");
}

void session_state_init(SessionState* session_state, SessionConfig* config) {
    assert(session_state != NULL);
    assert(config != NULL);

    session_state->modifiers = SESSION_MODIFIERS_BY_LEVEL[config->level];
    session_state->modifiers.status = SESSION_STATUS_RUNNING;
    session_time_init(&session_state->time);
}

void session_state_apply_modifiers(SessionState* session_state, const SessionModifiers* modifiers) {
    assert(session_state != NULL);
    assert(modifiers != NULL);

    session_state_log_modifiers(session_state);

    session_state->modifiers.prestige =
      apply_or_wrap_at_bounds(session_state->modifiers.prestige + modifiers->prestige, 0.0, 1.0);

    session_state->modifiers.hourly_rate += modifiers->hourly_rate;

    session_state->modifiers.satisfaction = apply_or_wrap_at_bounds(
      session_state->modifiers.satisfaction + modifiers->satisfaction, 0.0, 1.0);

    session_state->modifiers.attractiveness = apply_or_wrap_at_bounds(
      session_state->modifiers.attractiveness + modifiers->attractiveness, 0.0, 1.0);

    session_state->modifiers.satisfaction_daily_change = apply_or_wrap_at_bounds(
      session_state->modifiers.satisfaction_daily_change + modifiers->satisfaction_daily_change,
      -1.0,
      1.0);

    session_state->modifiers.balance = session_state->modifiers.balance + modifiers->balance;

    session_state->modifiers.daily_expenses =
      session_state->modifiers.daily_expenses + modifiers->daily_expenses;

    if (session_state->modifiers.frames_to_open_barrier <= modifiers->frames_to_open_barrier) {
        session_state->modifiers.frames_to_open_barrier = 0;
    } else {
        session_state->modifiers.frames_to_open_barrier =
          session_state->modifiers.frames_to_open_barrier - modifiers->frames_to_open_barrier;
    }

    session_state_log_modifiers(session_state);
}

bool session_state_should_spawn_vehicle(SessionState* session_state) {
    assert(session_state != NULL);

    const double ATTRACTIVENESS_MULTIPLIER = 1;
    const double SATISFACTION_MULTIPLIER = 0.5;

    double attractiveness_multiplier =
      1.0 + session_state->modifiers.attractiveness * ATTRACTIVENESS_MULTIPLIER;
    double satisfaction_multiplier =
      1.0 + session_state->modifiers.satisfaction * SATISFACTION_MULTIPLIER;
    double spawn_rate = session_state->modifiers.base_spawn_rate * attractiveness_multiplier *
                        satisfaction_multiplier;
    if (spawn_rate >= 1.0) {
        return true;
    }

    double random_value = random_0_to_1();
    return random_value < spawn_rate;
}

void session_state_handle_tick(SessionState* session_state) {
    assert(session_state != NULL);

    switch (session_time_tick(&session_state->time)) {
        case SESSION_TIME_TICK_NEW_DAY: {
            SessionModifiers modifiers = {};

            modifiers.balance = -session_state->modifiers.daily_expenses;
            modifiers.satisfaction = session_state->modifiers.satisfaction_daily_change;

            // Prestige changes based on satisfaction
            if (session_state->modifiers.satisfaction >= 0.75) {
                modifiers.prestige = 0.05;
            } else if (session_state->modifiers.satisfaction >= 0.5) {
                modifiers.prestige = 0.02;
            } else if (session_state->modifiers.satisfaction >= 0.25) {
                modifiers.prestige = 0.01;
            } else {
                modifiers.prestige = -0.01;
            }

            session_state_apply_modifiers(session_state, &modifiers);
            break;
        }
        case SESSION_TIME_TICK_NEW_HOUR:
        case SESSION_TIME_TICK_NEW_MINUTE:
            break;
    }
}
