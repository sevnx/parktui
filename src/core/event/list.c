#include "list.h"

#include <assert.h>

EventDescription RANDOM_EVENTS[] = {
    {
        .title = L"Welcome to the game !",
        .description = L"Here is more money to spend, enjoy 5000 dollars.",
        .occurrence = {
            .unique = {
                .occurrence_probability = 0.1,
            },
        },
        .occurrence_kind = EVENT_OCCURRENCE_UNIQUE,
        .outcome = {
            .direct = {
                .modifier = {
                    .balance = 5000.0,
                },
            },
        },
        .outcome_kind = EVENT_OUTCOME_DIRECT,
    },
    {
        .title = L"Employees are angry !",
        .description = L"The employees have become angry with you. Do you want to give them a bonus ?",
        .occurrence = {
            .repeatable = {
                .occurrence_probability = 0.1,
            },
        },
        .occurrence_kind = EVENT_OCCURRENCE_REPEATABLE,
        .outcome = {
            .choice = {
                .choices = {
                    {
                        .choice_text = L"Bonus",
                        .result_description = L"You gave them a bonus, costing you 1000 dollars. Gain 10\% satisfaction.",
                        .modifiers = {
                            .balance = -1000.0,
                            .satisfaction = 0.1,
                        },
                    },
                    {
                        .choice_text = L"No bonus",
                        .result_description = L"You did not give them a bonus, their work is now worse and clients are dissatisfied. Lose 10\% satisfaction.",
                        .modifiers = {
                            .balance = 0.0,
                            .satisfaction = -0.1,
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

bool check_condition_more_than_one_thousand_dollars(const SessionState* session_state) {
    return session_state->balance >= 5000;
}

EventDescription CONDITIONAL_EVENTS[] = {
    {
        .title = L"The mayor is impressed by your work !",
        .description = L"You have more than 5000 dollars, the mayor gives you a bonus. Here is 1000 dollars.",
        .occurrence = {
            .conditonal = {
                .check_condition = check_condition_more_than_one_thousand_dollars,
            },
        },
        .occurrence_kind = EVENT_OCCURRENCE_CONDITONAL,
        .outcome = {
            .direct = {
                .modifier = {
                    .balance = 1000.0,
                },
            },
        },
        .outcome_kind = EVENT_OUTCOME_DIRECT,
    }
};

const size_t CONDITIONAL_EVENT_COUNT = sizeof(CONDITIONAL_EVENTS) / sizeof(CONDITIONAL_EVENTS[0]);
