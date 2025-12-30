#pragma once

#include <stdint.h>

static const uint16_t SESSION_TIME_MINUTES_PER_HOUR = 60;
static const uint16_t SESSION_TIME_HOURS_PER_DAY = 24;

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
