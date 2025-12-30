#include "list.h"
#include "core/game/session_state.h"
#include <assert.h>

EventDescription RANDOM_EVENTS[] = {
    {
        .title = L"Welcome to the game !",
        .description = L"Here is a startup grant to help you begin. Enjoy 1000 dollars.",
        .occurrence = {
            .unique = {
                .multiplier = 1,
            },
        },
        .occurrence_kind = EVENT_OCCURRENCE_UNIQUE,
        .outcome = {
            .direct = {
                .modifier = {
                    .balance = 1000.0,
                },
            },
        },
        .outcome_kind = EVENT_OUTCOME_DIRECT,
    },
    {
        .title = L"Employees are dissatisfied !",
        .description = L"Your employees are unhappy with their working conditions. Give them a bonus?",
        .occurrence = {
            .repeatable = {
                .multiplier = 1,
            },
        },
        .occurrence_kind = EVENT_OCCURRENCE_REPEATABLE,
        .outcome = {
            .choice = {
                .choices = {
                    {
                        .choice_text = L"Give $500 bonus",
                        .result_description = L"Employees are happy! Service quality improves. +15\% satisfaction.",
                        .modifiers = {
                            .balance = -500.0,
                            .satisfaction = 0.15,
                            .satisfaction_daily_change = 0.002,
                        },
                    },
                    {
                        .choice_text = L"Refuse",
                        .result_description = L"Employee morale drops. Service quality worsens. -12\% satisfaction.",
                        .modifiers = {
                            .balance = 0.0,
                            .satisfaction = -0.12,
                            .satisfaction_daily_change = -0.001,
                        },
                    },
                },
                .choice_count = 2,
            },
        },
        .outcome_kind = EVENT_OUTCOME_CHOICE,
    }
};

const size_t RANDOM_EVENT_COUNT = sizeof(RANDOM_EVENTS) / sizeof(RANDOM_EVENTS[0]);

bool check_condition_profitable_buisness(const SessionState* session_state) {
    return session_state->modifiers.balance >= 3000;
}

bool check_condition_bankrupt(const SessionState* session_state) {
    return session_state->modifiers.balance < -1000.0;
}

bool check_condition_enough_days(const SessionState* session_state) {
    return session_state->time.days >= 60;
}

bool check_condition_rich_enough(const SessionState* session_state) {
    return session_state->modifiers.balance >= 100000.0;
}

EventDescription CONDITIONAL_EVENTS[] = {
    {
        .title = L"Bankruptcy !",
        .description = L"Your parking lot is bankrupt! You lose the game.",
        .occurrence = {
            .conditonal = {
                .check_condition = check_condition_bankrupt,
            },
        },
        .occurrence_kind = EVENT_OCCURRENCE_CONDITONAL,
        .outcome = {
            .direct = {
                .modifier = {
                    .status = SESSION_STATUS_LOST,
                },
            },
        },
    },
    {
        .title = L"You are rich !",
        .description = L"You have accumulated enough wealth to sell off your business",
        .occurrence = {
            .conditonal = {
                .check_condition = check_condition_rich_enough,
            },
        },
        .occurrence_kind = EVENT_OCCURRENCE_CONDITONAL,
        .outcome = {
            .direct = {
                .modifier = {
                    .status = SESSION_STATUS_WON,
                },
            },
        },
    },
        {
        .title = L"Congratulations !",
        .description = L"After 30 days, you have successfully managed your parking lot. You win the game.",
        .occurrence = {
            .conditonal = {
                .check_condition = check_condition_enough_days,
            },
        },
        .occurrence_kind = EVENT_OCCURRENCE_CONDITONAL,
        .outcome = {
            .direct = {
                .modifier = {
                    .status = SESSION_STATUS_WON,
                },
            },
        },
    }
};

const size_t CONDITIONAL_EVENT_COUNT = sizeof(CONDITIONAL_EVENTS) / sizeof(CONDITIONAL_EVENTS[0]);
