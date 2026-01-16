#pragma once

#include "core/game/session_time.h"

#define SATISFACTION_DAILY_CHANGE_MIN -0.2
#define SATISFACTION_DAILY_CHANGE_MAX 0.2

#define SATISFACTION_MIN 0.0
#define SATISFACTION_MAX 1.0

#define PRESTIGE_MIN 0.0
#define PRESTIGE_MAX 1.0

#define ATTRACTIVENESS_MIN 0.0
#define ATTRACTIVENESS_MAX 2.0

#define FRAMES_TO_OPEN_BARRIER_MIN 0
#define FRAMES_TO_OPEN_BARRIER_MAX INT8_MAX

#define DAILY_EXPENSES_MIN 0
#define DAILY_EXPENSES_MAX 10000

typedef struct {
    uint32_t total_cars_entered;
    double total_money_earned;
} SessionStatistics;

typedef enum {
    SESSION_STATUS_RUNNING,
    SESSION_STATUS_WON,
    SESSION_STATUS_LOST,
} SessionStatus;

typedef struct {
    SessionStatus status;
    // Number of frames to open the barrier
    int8_t frames_to_open_barrier;
    // Base spawn rate for cars
    double base_spawn_rate;
    // Hourly rate for cars
    double hourly_rate;
    // (0.0 - 1.0) Prestige of the parking, affects stay duration
    double prestige;
    // (0.0 - X.X) Attractiveness of the parking, affects spawn rate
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
    // Number of cars waiting to enter the parking lot
    uint16_t waiting_to_spawn_count;
} SessionModifiers;

typedef struct {
    SessionStatistics statistics;
    SessionModifiers modifiers;
    SessionTime time;
} SessionState;

void session_state_init(SessionState* session_state, SessionModifiers base_modifiers);

void session_state_apply_modifiers(SessionState* session_state, const SessionModifiers* modifiers);

void session_state_handle_tick(SessionState* session_state);
