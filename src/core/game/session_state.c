#include "session_state.h"
#include "lib/alloc/arena.h"
#include "lib/random/random.h"
#include <assert.h>

uint8_t uint8_apply_or_wrap_at_bounds(uint8_t value, uint8_t min, uint8_t max) {
    if (value + min > max) {
        return max;
    }
    return value + min;
}

int8_t int8_apply_or_wrap_at_bounds(int8_t value, int8_t min, int8_t max) {
    if (value < min) {
        return min;
    } else if (value > max) {
        return max;
    }
    return value;
}

double double_apply_or_wrap_at_bounds(double value, double min, double max) {
    if (value < min) {
        return min;
    } else if (value > max) {
        return max;
    }
    return value;
}

void session_state_init(SessionState* session_state, SessionModifiers base_modifiers) {
    assert(session_state != NULL);

    session_state->modifiers = base_modifiers;
    session_state->statistics = (SessionStatistics){};
    session_state->modifiers.status = SESSION_STATUS_RUNNING;
    session_time_init(&session_state->time);
}

void session_state_apply_modifiers(SessionState* session_state, const SessionModifiers* modifiers) {
    assert(session_state != NULL);
    assert(modifiers != NULL);

    session_state->modifiers.status = modifiers->status;

    session_state->modifiers.prestige = double_apply_or_wrap_at_bounds(
      session_state->modifiers.prestige + modifiers->prestige, PRESTIGE_MIN, PRESTIGE_MAX);

    session_state->modifiers.hourly_rate += modifiers->hourly_rate;

    session_state->modifiers.satisfaction = double_apply_or_wrap_at_bounds(
      session_state->modifiers.satisfaction + modifiers->satisfaction,
      SATISFACTION_MIN,
      SATISFACTION_MAX);

    session_state->modifiers.attractiveness = double_apply_or_wrap_at_bounds(
      session_state->modifiers.attractiveness + modifiers->attractiveness,
      ATTRACTIVENESS_MIN,
      ATTRACTIVENESS_MAX);

    session_state->modifiers.satisfaction_daily_change = double_apply_or_wrap_at_bounds(
      session_state->modifiers.satisfaction_daily_change + modifiers->satisfaction_daily_change,
      SATISFACTION_DAILY_CHANGE_MIN,
      SATISFACTION_DAILY_CHANGE_MAX);

    session_state->modifiers.balance = session_state->modifiers.balance + modifiers->balance;

    session_state->modifiers.daily_expenses =
      double_apply_or_wrap_at_bounds(session_state->modifiers.daily_expenses + modifiers->daily_expenses,
                                     DAILY_EXPENSES_MIN,
                                     DAILY_EXPENSES_MAX);

    session_state->modifiers.frames_to_open_barrier = int8_apply_or_wrap_at_bounds(
      session_state->modifiers.frames_to_open_barrier + modifiers->frames_to_open_barrier,
      FRAMES_TO_OPEN_BARRIER_MIN,
      FRAMES_TO_OPEN_BARRIER_MAX);

    session_state->modifiers.waiting_to_spawn_count =
      uint8_apply_or_wrap_at_bounds((uint8_t)(session_state->modifiers.waiting_to_spawn_count +
                                              modifiers->waiting_to_spawn_count),
                                    0,
                                    UINT8_MAX);

    session_state->modifiers.base_spawn_rate = double_apply_or_wrap_at_bounds(
      session_state->modifiers.base_spawn_rate + modifiers->base_spawn_rate, 0.0, 1.0);
}

double apply_multiplier(double modifier, double multiplier) {
    const double NEGATIVE_THRESHOLD = 0.4;
    if (modifier < NEGATIVE_THRESHOLD) {
        const double base_positive_multiplier = 1.0;
        return base_positive_multiplier + modifier * multiplier;
    } else {
        const double base_negative_multiplier = 0.75;
        return base_negative_multiplier - (NEGATIVE_THRESHOLD - modifier) * multiplier;
    }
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

    const double ATTRACTIVENESS_MULTIPLIER = 1.5;
    const double SATISFACTION_MULTIPLIER = 1.2;

    double attractiveness_multiplier =
      apply_multiplier(session_state->modifiers.attractiveness, ATTRACTIVENESS_MULTIPLIER);
    double satisfaction_multiplier =
      apply_multiplier(session_state->modifiers.satisfaction, SATISFACTION_MULTIPLIER);

    double spawn_rate = session_state->modifiers.base_spawn_rate * attractiveness_multiplier *
                        satisfaction_multiplier;

    if (spawn_rate >= 1.0) {
        session_state->modifiers.waiting_to_spawn_count++;
    }

    double random_value = random_0_to_1();
    if (random_value < spawn_rate) {
        session_state->modifiers.waiting_to_spawn_count++;
    }
}
