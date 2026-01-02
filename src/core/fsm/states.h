#pragma once

typedef enum {
    STATE_NONE = -1,
    STATE_CONFIGURING = 0,
    STATE_PLAYING,
    STATE_PAUSE,
    STATE_UPGRADE,
    STATE_FINISHED,
} StateKind;
