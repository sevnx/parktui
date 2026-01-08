#pragma once

/** Overlay discriminator for STATE_PAUSE */
#include "core/fsm/dialog.h"
#include "core/game/session_state.h"

typedef enum {
    OVERLAY_PAUSE,
    OVERLAY_UPGRADE,
    OVERLAY_DIALOG,
} OverlayKind;

typedef union {
    struct {
        char unused;
    } pause;
    struct {
        char unused;
    } upgrade;
    struct {
        DialogContext dialog;
    } dialog;
} OverlayData;

typedef struct {
    OverlayKind kind;
    OverlayData data;
} PausePayload;

/** Main transition payload - uses existing StateKind as discriminator */
typedef union {
    struct {
        char unused;
    } configuring;
    struct {
        char unused;
    } playing;
    struct {
        PausePayload pause;
    } paused;
    struct {
        SessionStatus status;
    } finished;
} StateEnterPayload;

typedef enum {
    STATE_NONE = -1,
    STATE_CONFIGURING = 0,
    STATE_PLAYING,
    STATE_PAUSE,
    STATE_FINISHED,
} StateKind;
