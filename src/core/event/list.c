#include "list.h"

#include <assert.h>

bool check_condition_more_than_one_thousand_dollars(const SessionState* session_state) {
    return session_state->balance >= 1000;
}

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
        .title = L"You are late for work !",
        .description = L"You are late for work. You can either stay late or leave early.",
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
                        .choice_text = L"Stay late",
                        .result_description = L"You stayed late and got a bonus. Here is 1000 dollars.",
                        .modifiers = {
                            .balance = 1000.0,
                        },
                    },
                    {
                        .choice_text = L"Leave early",
                        .result_description = L"You left early and got a warning. Here is 1000 dollars.",
                        .modifiers = {
                            .balance = -1000.0,
                        },
                    },
                },
                .choice_count = 1,
            },
        },
        .outcome_kind = EVENT_OUTCOME_CHOICE,
    }
};

const size_t RANDOM_EVENT_COUNT = sizeof(RANDOM_EVENTS) / sizeof(RANDOM_EVENTS[0]);

EventDescription CONDITIONAL_EVENTS[] = {
    {
        .title = L"You have more than 1000 dollars, the mayor gives you a bonus !",
        .description = L"You have more than 1000 dollars, the mayor gives you a bonus. Here is 1000 dollars.",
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
