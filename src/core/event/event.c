#include "event.h"

#include <assert.h>

void event_init(Event* event, EventDescription* description) {
    assert(event != NULL);
    assert(description != NULL);

    event->description = description;
    event->triggered = false;
}
