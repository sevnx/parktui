#pragma once

#include "core/config/session_config.h"
#include "core/game/session_time.h"

typedef struct {
    uint32_t total_cars_entered;
    double total_money_earned;
} SessionStatistics;

typedef enum {
    SESSION_STATUS_RUNNING,
    SESSION_STATUS_WON,
    SESSION_STATUS_LOST,
    SESSION_STATUS_ABANDONED,
} SessionStatus;

typedef struct {
    SessionStatus status;
    // Number of frames to open the barrier
    uint8_t frames_to_open_barrier;
    // Base spawn rate for cars
    double base_spawn_rate;
    // Hourly rate for caers
    double hourly_rate;
    // (0.0 - 1.0) Prestige of the parking, affects stay duration
    double prestige;
    // (0.0 - 1.0) Attractiveness of the parking, affects spawn rate
    double attractiveness;
    // (0.0 - 1.0) Current satisfaction
    double satisfaction;
    // (-1.0 - 1.0) Daily change in satisfaction
    double satisfaction_daily_change;
    // Current balance
    double balance;
    // Daily expenses of the parking
    double daily_expenses;
    // Random event occurrence probability
    double random_event_occurrence_probability;
} SessionModifiers;

typedef struct {
    SessionStatistics statistics;
    SessionModifiers modifiers;
    SessionTime time;
} SessionState;

void session_state_init(SessionState* session_state, SessionConfig* session_config);

void session_state_apply_modifiers(SessionState* session_state, const SessionModifiers* modifiers);

bool session_state_should_spawn_vehicle(SessionState* session_state);

void session_state_handle_tick(SessionState* session_state);
