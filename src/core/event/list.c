#include "list.h"
#include "core/event/event.h"
#include "core/game/session_state.h"
#include <assert.h>

EventDescription RANDOM_EVENTS[] = {
    {
        .title = L"A gift from the city !",
        .description = L"The city has accepted your application for investment. You have received $1000 to invest in your business.",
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
        .title = L"The barrier is broken !",
        .description = L"The barrier is broken, and you need to replace it with a worse one. This increases the time to open, and costs you $1000.",
        .occurrence = {
            .repeatable = {
                .multiplier = 1,
            },
        },
        .occurrence_kind = EVENT_OCCURRENCE_UNIQUE,
        .outcome = {
            .direct = {
                .modifier = {
                    .frames_to_open_barrier = 10,
                    .balance = -1000.0,
                },
            },
        },
        .outcome_kind = EVENT_OUTCOME_DIRECT,
    },
    {
        .title = L"Increased costs !",
        .description = L"The city is dealing with a budget crisis and has increased taxes. Your daily expenses have increased by $200.",
        .occurrence = {
            .repeatable = {
                .multiplier = 1,
            },
        },
        .occurrence_kind = EVENT_OCCURRENCE_REPEATABLE,
        .outcome = {
            .direct = {
                .modifier = {
                    .daily_expenses = 200.0,
                },
            },
        },
        .outcome_kind = EVENT_OUTCOME_DIRECT,
    },
    {
        .title = L"A new competitor !",
        .description = L"A new competitor has opened a parking lot in the area. Your parking lot is now competing for customers",
        .occurrence = {
            .unique = {
                .multiplier = 1,
            },
        },
        .occurrence_kind = EVENT_OCCURRENCE_UNIQUE,
        .outcome = {
            .choice = {
                .choices = {
                    {
                        .choice_text = L"Lower prices",
                        .result_description = L"Your parking lot is now more competitive. Attractiveness increases by 10%.",
                        .modifiers = {
                            .hourly_rate = -1.0,
                            .attractiveness = 0.1,
                        },
                    },
                    {
                        .choice_text = L"Do nothing",
                        .result_description = L"Your parking lot lost some customers. Attractiveness decreases by 10%.",
                        .modifiers = {
                            .attractiveness = -0.1,
                        },
                    },
                },
                .choice_count = 2,
            },
        },
        .outcome_kind = EVENT_OUTCOME_CHOICE,
    },
    {
        .title = L"An event near you !",
        .description = L"An event is happening near your parking lot. Buy ads to attract more customers ?",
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
                        .choice_text = L"Buy ads (500$)",
                        .result_description = L"People attending the event have seen the adds and are coming to your parking lot.",
                        .modifiers = {
                            .balance = -500.0,
                            .waiting_to_spawn_count = 100,
                        },
                    },
                    {
                        .choice_text = L"Do nothing",
                        .result_description = L"You missed out on a good occasion, but nothing happened.",
                        .modifiers = {
                            
                        },
                    },
                },
                .choice_count = 2,
            },
        },
        .outcome_kind = EVENT_OUTCOME_CHOICE,
    },
    {
        .title = L"Employees are dissatisfied !",
        .description = L"Your employees are unhappy with their working conditions. Will you meet their demands and increase their salary ? This will increase your daily expenses by $100. You can also give them a $1000 bonus.",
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
                        .choice_text = L"Raise salaries",
                        .result_description = L"Employees are happy! Service quality improves. +15\% satisfaction.",
                        .modifiers = {
                            .daily_expenses = 100.0,
                            .satisfaction = 0.15,
                            .satisfaction_daily_change = 0.002,
                        },
                    },
                    {
                        .choice_text = L"Give bonus",
                        .result_description = L"Employees are satisfied with the bonus, but the service quality is not improved.",
                        .modifiers = {
                            .balance = -1000.0,
                        },
                    },
                    {
                        .choice_text = L"Refuse",
                        .result_description = L"Employee morale drops. Service quality worsens. -12\% satisfaction.",
                        .modifiers = {
                            .satisfaction = -0.12,
                            .satisfaction_daily_change = -0.005,
                        },
                    },
                    {
                        .choice_text = L"Ignore",
                        .result_description = L"Employees are furious. Service quality worsens. -20\% satisfaction.",
                        .modifiers = {
                            .satisfaction = -0.20,
                            .satisfaction_daily_change = -0.01,
                        },
                    },
                },
                .choice_count = 4,
            },
        },
        .outcome_kind = EVENT_OUTCOME_CHOICE,
    }
};

const size_t RANDOM_EVENT_COUNT = sizeof(RANDOM_EVENTS) / sizeof(RANDOM_EVENTS[0]);

bool check_condition_bankrupt_bailout(const SessionState* session_state) {
    return session_state->modifiers.balance < -1000.0;
}

bool check_condition_bankrupt(const SessionState* session_state) {
    return session_state->modifiers.balance < -5000.0;
}

bool check_condition_enough_days(const SessionState* session_state) {
    return session_state->time.days >= 50;
}

bool check_condition_rich_enough(const SessionState* session_state) {
    return session_state->modifiers.balance >= 50000.0;
}

bool check_condition_end_game(const SessionState* session_state) {
    return check_condition_enough_days(session_state) || check_condition_rich_enough(session_state);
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
        .outcome_kind = EVENT_OUTCOME_DIRECT,
    },
    {
        .title = L"Bailout !", 
        .description = L"You have lost all your money, but you receive a loan from a rich investor, who demands a lot of interest, paid daily",
        .occurrence = {
            .conditonal = {
                .check_condition = check_condition_bankrupt_bailout,
            },
        },
        .occurrence_kind = EVENT_OCCURRENCE_CONDITONAL,
        .outcome = {
            .direct = {
                .modifier = {
                    .balance = 5000.0,
                    .daily_expenses = 400.0,
                },
            },
        },
        .outcome_kind = EVENT_OUTCOME_DIRECT,
    },
    {
        .title = L"A buyer is interested !",
        .description = L"A millionaire is impressed by your buisness and is willing to buy it for $1000000. Do you accept ?",
        .occurrence = {
            .conditonal = {
                .check_condition = check_condition_end_game,
            },
        },
        .occurrence_kind = EVENT_OCCURRENCE_CONDITONAL,
        .outcome = {
            .choice = {
                .choices = {
                    {
                        .choice_text = L"Accept",
                        .result_description = L"You have sold your business, and can retire comfortably. You won !",
                        .modifiers = {
                            .status = SESSION_STATUS_WON,
                        },
                    },
                    {
                        .choice_text = L"Refuse",
                        .result_description = L"The millionaire is disappointed and leaves. You later find out that your parking lot has been sabotaged by him. Your attractiveness / prestige / satisfaction all drop to 0.",
                        .modifiers = {
                            // This is fine because the minimum is 0.0
                            .attractiveness = -999.0,
                            .base_spawn_rate = -1.0,
                            .prestige = -1.0,
                            .satisfaction = -1.0,
                            .satisfaction_daily_change = -1.0,
                        },
                    },
                },
                .choice_count = 2,
            },
        },
        .outcome_kind = EVENT_OUTCOME_CHOICE,
    }
};

const size_t CONDITIONAL_EVENT_COUNT = sizeof(CONDITIONAL_EVENTS) / sizeof(CONDITIONAL_EVENTS[0]);
