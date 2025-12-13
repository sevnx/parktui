#include "manager.h"
#include "core/event/event.h"
#include "lib/error/exit.h"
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
                        size_t conditional_event_count,
                        double random_event_occurrence_probability) {
    assert(manager != NULL);
    assert(random_events != NULL);
    assert(conditional_events != NULL);
    assert(random_event_occurrence_probability >= 0.0 &&
           random_event_occurrence_probability <= 1.0);

    manager->random_event_occurrence_probability = random_event_occurrence_probability;
    manager->random_events = arena_alloc(arena, random_event_count * sizeof(Event));
    manager->random_event_count = random_event_count;
    manager->total_random_event_multiplier = 0.0;
    for (size_t i = 0; i < random_event_count; i++) {
        event_init(&manager->random_events[i], &random_events[i]);

        switch (random_events[i].occurrence_kind) {
            case EVENT_OCCURRENCE_UNIQUE:
                manager->total_random_event_multiplier +=
                  random_events[i].occurrence.unique.multiplier;
                break;
            case EVENT_OCCURRENCE_REPEATABLE:
                manager->total_random_event_multiplier +=
                  random_events[i].occurrence.repeatable.multiplier;
                break;
            case EVENT_OCCURRENCE_CONDITONAL:
            default:
                assert(false);
        }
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

    // Do we trigger the event
    double random_value = random_0_to_1();
    if (random_value > manager->random_event_occurrence_probability) {
        return NULL;
    }

    // Which event to trigger
    uint16_t random_multiplier = random_0_to_n(manager->total_random_event_multiplier);
    for (size_t i = 0; i < manager->random_event_count; i++) {
        Event* random_event = &manager->random_events[i];

        if (random_event->description->occurrence_kind == EVENT_OCCURRENCE_UNIQUE) {
            if (random_event->triggered) {
                continue;
            } else {
                manager->total_random_event_multiplier -=
                  random_event->description->occurrence.unique.multiplier;
            }
        }
        random_event->triggered = true;

        switch (random_event->description->occurrence_kind) {
            case EVENT_OCCURRENCE_UNIQUE:
                random_multiplier -= random_event->description->occurrence.unique.multiplier;
                if (random_multiplier <= 0) {
                    return random_event;
                }
                break;
            case EVENT_OCCURRENCE_REPEATABLE:
                random_multiplier -= random_event->description->occurrence.repeatable.multiplier;
                if (random_multiplier <= 0) {
                    return random_event;
                }
                break;
            case EVENT_OCCURRENCE_CONDITONAL:
            default:
                assert(false);
        }
    }

    EXIT_WITH_MESSAGE("Failed to trigger random event");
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
