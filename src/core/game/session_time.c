#include "session_time.h"
#include <assert.h>
#include <stdlib.h>

void session_time_init(SessionTime* session_time) {
    assert(session_time != NULL);

    session_time->days = 0;
    session_time->hours = 0;
    session_time->minutes = 0;
}

SessionTimeTick session_time_tick(SessionTime* session_time) {
    assert(session_time != NULL);

    SessionTimeTick tick = SESSION_TIME_TICK_NEW_MINUTE;

    session_time->minutes++;
    if (session_time->minutes >= 60) {
        session_time->minutes = 0;
        session_time->hours++;
        tick = SESSION_TIME_TICK_NEW_HOUR;
    }
    if (session_time->hours >= 24) {
        session_time->hours = 0;
        session_time->days++;
        tick = SESSION_TIME_TICK_NEW_DAY;
    }
    return tick;
}
