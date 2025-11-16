#pragma once

#include "core/game/session_state.h"
#include <stdbool.h>
#include <stdint.h>

#define MODAL_TITLE_MAX_LENGTH 64
#define MODAL_MESSAGE_MAX_LENGTH 256
#define MODAL_OPTIONS_MAX_COUNT 4
#define MODAL_OPTION_MAX_LENGTH 16

typedef enum {
    /** No modal */
    MODAL_KIND_EMPTY = -1,
    /** Modal with a single confirmation button */
    MODAL_KIND_CONFIRM,
    /** Modal with a list of options to select from */
    MODAL_KIND_SELECT,
} ModalKind;

typedef void (*ModalConfirmCallback)(void* fsm, void* context);

typedef void (*ModalSelectCallback)(void* fsm, void* context, uint8_t option_index);
typedef void (*ModalSelectResultTextCallback)(uint8_t option_index,
                                              wchar_t* result_text,
                                              size_t result_text_max_length);

typedef union {
    struct {
        char unused;
    } empty;
    struct {
        ModalConfirmCallback on_confirm;
    } confirm;
    struct {
        ModalSelectCallback on_select;
        /** Called after the user confirms a selection, to get the message to display */
        ModalSelectResultTextCallback on_result_text;
        uint8_t selected_option;
    } select;
} ModalData;

typedef struct {
    ModalKind kind;
    ModalData data;
    void* context;
    wchar_t title[MODAL_TITLE_MAX_LENGTH + 1];
    wchar_t message[MODAL_MESSAGE_MAX_LENGTH + 1];
    wchar_t options[MODAL_OPTIONS_MAX_COUNT][MODAL_OPTION_MAX_LENGTH + 1];
    uint8_t option_count;
} ModalContext;

void modal_init_empty(ModalContext* modal);

void modal_init_confirm(ModalContext* modal,
                        const wchar_t* title,
                        const wchar_t* message,
                        ModalConfirmCallback on_confirm,
                        void* context);

void modal_init_select(ModalContext* modal,
                       const wchar_t* title,
                       const wchar_t* message,
                       wchar_t* options[],
                       uint8_t option_count,
                       ModalSelectCallback on_select,
                       ModalSelectResultTextCallback on_result_text,
                       void* context);
