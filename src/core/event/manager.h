#pragma once

#include "event.h"
#include "lib/alloc/arena.h"
#include <stddef.h>

typedef struct {
    Event* random_events;
    size_t random_event_count;
    double total_random_event_occurrence_probability;

    Event* conditional_events;
    size_t conditional_event_count;
} EventManager;

void event_manager_init(
    EventManager* manager,
    Arena* arena,
                        EventDescription* random_events,
                        size_t random_event_count,
                        EventDescription* conditional_events,
                        size_t conditional_event_count);

Event* event_manager_try_trigger_random_event(EventManager* manager);

Event* event_manager_try_trigger_conditional_event(EventManager* manager,
                                                   const SessionState* session_state);
