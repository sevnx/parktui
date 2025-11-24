#include "manager.h"
#include "core/event/event.h"
#include "lib/logger/logger.h"
#include "lib/random/random.h"

#include <assert.h>
#include <stdbool.h>
#include <stdlib.h>

void event_manager_init(EventManager* manager,
                        Arena* arena,
                        EventDescription* random_events,
                        size_t random_event_count,
                        EventDescription* conditional_events,
                        size_t conditional_event_count) {
    assert(manager != NULL);
    assert(random_events != NULL);
    assert(conditional_events != NULL);

    manager->random_events = arena_alloc(arena, random_event_count * sizeof(Event));
    manager->random_event_count = random_event_count;
    manager->total_random_event_occurrence_probability = 0.0;
    for (size_t i = 0; i < random_event_count; i++) {
        event_init(&manager->random_events[i], &random_events[i]);

        switch (random_events[i].occurrence_kind) {
            case EVENT_OCCURRENCE_UNIQUE:
                manager->total_random_event_occurrence_probability +=
                  random_events[i].occurrence.unique.occurrence_probability;
                break;
            case EVENT_OCCURRENCE_REPEATABLE:
                manager->total_random_event_occurrence_probability +=
                  random_events[i].occurrence.repeatable.occurrence_probability;
                break;
            case EVENT_OCCURRENCE_CONDITONAL:
            default:
                assert(false);
        }
    }

    if (manager->total_random_event_occurrence_probability >= 1.0) {
        LOG_CRITICAL("Total random event occurrence probability is greater than or equal to 1.0");
    }

    manager->conditional_events = arena_alloc(arena, conditional_event_count * sizeof(Event));
    manager->conditional_event_count = conditional_event_count;
    for (size_t i = 0; i < conditional_event_count; i++) {
        event_init(&manager->conditional_events[i], &conditional_events[i]);

        if (conditional_events[i].occurrence_kind != EVENT_OCCURRENCE_CONDITONAL) {
            assert(false);
        }
    }
}

Event* event_manager_try_trigger_random(EventManager* manager) {
    assert(manager != NULL);
    assert(manager->total_random_event_occurrence_probability < 1.0);

    double random_value = random_0_to_1();
    if (random_value > manager->total_random_event_occurrence_probability) {
        return NULL;
    }

    double cumulative_probability = 0.0;
    for (size_t i = 0; i < manager->random_event_count; i++) {
        Event* random_event = &manager->random_events[i];

        if (random_event->triggered) {
            continue;
        }

        switch (random_event->description->occurrence_kind) {
            case EVENT_OCCURRENCE_UNIQUE:
                cumulative_probability +=
                  random_event->description->occurrence.unique.occurrence_probability;
                break;
            case EVENT_OCCURRENCE_REPEATABLE:
                cumulative_probability +=
                  random_event->description->occurrence.repeatable.occurrence_probability;
                break;
            case EVENT_OCCURRENCE_CONDITONAL:
            default:
                assert(false);
        }

        if (cumulative_probability >= random_value) {
            if (random_event->description->occurrence_kind == EVENT_OCCURRENCE_UNIQUE) {
                random_event->triggered = true;

                manager->total_random_event_occurrence_probability -=
                  random_event->description->occurrence.unique.occurrence_probability;
            }
            return &manager->random_events[i];
        }
    }

    LOG_CRITICAL("Failed to trigger random event, random value: %f, cumulative probability: %f",
                 random_value,
                 cumulative_probability);
    return NULL;
}

Event* event_manager_try_trigger_conditional(EventManager* manager,
                                             const SessionState* session_state) {
    assert(manager != NULL);
    assert(session_state != NULL);

    for (size_t i = 0; i < manager->conditional_event_count; i++) {
        Event* conditional_event = &manager->conditional_events[i];

        if (conditional_event->triggered) {
            continue;
        }

        if (conditional_event->description->occurrence.conditonal.check_condition(session_state)) {
            conditional_event->triggered = true;
            return conditional_event;
        }
    }

    return NULL;
}
