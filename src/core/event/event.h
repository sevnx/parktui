#pragma once

#include "core/fsm/dialog.h"
#include "core/game/session_state.h"
#include <stdbool.h>

#define EVENT_TITLE_MAX_LENGTH 64
#define EVENT_DESCRIPTION_MAX_LENGTH 256
#define EVENT_OPTIONS_MAX_COUNT DIALOG_OPTIONS_MAX_COUNT

/** Describes the outcome of an event */
typedef enum {
    EVENT_OUTCOME_DIRECT,
    EVENT_OUTCOME_CHOICE,
} EventOutcomeKind;

typedef struct {
    wchar_t choice_text[DIALOG_OPTION_MAX_LENGTH + 1];
    wchar_t result_description[EVENT_DESCRIPTION_MAX_LENGTH];
    SessionModifiers modifiers;
} EventChoice;

typedef union {
    struct {
        SessionModifiers modifier;
    } direct;
    struct {
        EventChoice choices[DIALOG_OPTIONS_MAX_COUNT];
        uint8_t choice_count;
    } choice;
} EventOutcome;

/** Describes the way in which an event can occur */
typedef enum {
    EVENT_OCCURRENCE_UNIQUE,
    EVENT_OCCURRENCE_REPEATABLE,
    EVENT_OCCURRENCE_CONDITONAL
} EventOccurrenceKind;

typedef union {
    struct {
        uint8_t multiplier;
    } unique;
    struct {
        uint8_t multiplier;
    } repeatable;
    struct {
        bool (*check_condition)(const SessionState* session_state);
    } conditonal;
} EventOccurrence;

/** Describes an event, as stored in the event manager */
typedef struct {
    wchar_t title[EVENT_TITLE_MAX_LENGTH];
    wchar_t description[EVENT_DESCRIPTION_MAX_LENGTH];
    EventOccurrenceKind occurrence_kind;
    EventOccurrence occurrence;
    EventOutcomeKind outcome_kind;
    EventOutcome outcome;
} EventDescription;

typedef struct {
    EventDescription* description;
    bool triggered;
} Event;

void event_init(Event* event, EventDescription* description);

void event_to_dialog_context(Event* event, DialogContext* dialog_context);
