#include "event.h"
#include "core/fsm/dialog.h"
#include "core/fsm/fsm.h"

#include <assert.h>

// Utility callbacks
void event_dialog_confirm_callback(void* fsm, void* context) {
    FSM* fsm_ptr = (FSM*)fsm;
    EventDescription* event_description = (EventDescription*)context;

    session_state_apply_modifiers(&fsm_ptr->current_session->session_state,
                                  &event_description->outcome.direct.modifier);
}

void event_dialog_select_callback(void* fsm, void* context, uint8_t option_index) {
    FSM* fsm_ptr = (FSM*)fsm;
    EventDescription* event_description = (EventDescription*)context;

    session_state_apply_modifiers(
      &fsm_ptr->current_session->session_state,
      &event_description->outcome.choice.choices[option_index].modifiers);
}

void event_dialog_select_result_text_callback(void* fsm,
                                              void* context,
                                              uint8_t option_index,
                                              wchar_t* result_text,
                                              size_t result_text_max_length) {
    (void)fsm;
    EventDescription* event_description = (EventDescription*)context;

    wcsncpy(result_text,
            event_description->outcome.choice.choices[option_index].result_description,
            result_text_max_length);
}

void event_init(Event* event, EventDescription* description) {
    assert(event != NULL);
    assert(description != NULL);

    event->description = description;
    event->triggered = false;
}

void event_to_dialog_context(Event* event, DialogContext* dialog_context) {
    assert(event != NULL);
    assert(dialog_context != NULL);

    switch (event->description->outcome_kind) {
        case EVENT_OUTCOME_DIRECT:

            dialog_init_confirm(dialog_context,
                                event->description->title,
                                event->description->description,
                                event_dialog_confirm_callback,
                                event->description);
            break;
        case EVENT_OUTCOME_CHOICE:;
            wchar_t* options[DIALOG_OPTIONS_MAX_COUNT];
            for (int i = 0; i < event->description->outcome.choice.choice_count; i++) {
                options[i] = event->description->outcome.choice.choices[i].choice_text;
            }
            dialog_init_select(dialog_context,
                               event->description->title,
                               event->description->description,
                               options,
                               event->description->outcome.choice.choice_count,
                               event_dialog_select_callback,
                               event_dialog_select_result_text_callback,
                               event->description);
    }
}
