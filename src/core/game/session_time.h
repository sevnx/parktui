#pragma once

#include <stdint.h>

#define SESSION_TIME_DAYS_MAX 1000
#define SESSION_TIME_MINUTES_PER_TICK 1
#define SESSION_TIME_HOURS_PER_DAY 24
#define SESSION_TIME_MINUTES_PER_HOUR 60
#define SESSION_TIME_MAX_TICKS                                                                     \
    (SESSION_TIME_HOURS_PER_DAY * SESSION_TIME_MINUTES_PER_HOUR * SESSION_TIME_MINUTES_PER_TICK)

typedef enum {
    SESSION_TIME_TICK_NEW_DAY,
    SESSION_TIME_TICK_NEW_HOUR,
    SESSION_TIME_TICK_NEW_MINUTE,
} SessionTimeTick;

typedef struct {
    uint16_t days;
    uint8_t hours;
    uint8_t minutes;
} SessionTime;

void session_time_init(SessionTime* session_time);

SessionTimeTick session_time_tick(SessionTime* session_time);
