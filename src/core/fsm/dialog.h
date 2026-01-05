#pragma once

#include <stdbool.h>
#include <stdint.h>
#include <wchar.h>

#define DIALOG_TITLE_MAX_LENGTH 64
#define DIALOG_MESSAGE_MAX_LENGTH 256
#define DIALOG_OPTIONS_MAX_COUNT 4
#define DIALOG_OPTION_MAX_LENGTH 16

typedef enum {
    /** No dialog */
    DIALOG_KIND_EMPTY = -1,
    /** Dialog with a single confirmation button */
    DIALOG_KIND_CONFIRM,
    /** Dialog with a list of options to select from */
    DIALOG_KIND_SELECT,
} DialogKind;

typedef void (*DialogConfirmCallback)(void* fsm, void* context);

typedef void (*DialogSelectCallback)(void* fsm, void* context, uint8_t option_index);
typedef void (*DialogSelectResultTextCallback)(void* fsm,
                                               void* context,
                                               uint8_t option_index,
                                               wchar_t* result_text,
                                               size_t result_text_max_length);

typedef union {
    struct {
        char unused;
    } empty;
    struct {
        DialogConfirmCallback on_confirm;
    } confirm;
    struct {
        DialogSelectCallback on_select;
        /** Called after the user confirms a selection, to get the message to display */
        DialogSelectResultTextCallback on_result_text;
        uint8_t selected_option;
    } select;
} DialogData;

typedef struct {
    DialogKind kind;
    DialogData data;
    void* context;
    wchar_t title[DIALOG_TITLE_MAX_LENGTH + 1];
    wchar_t message[DIALOG_MESSAGE_MAX_LENGTH + 1];
    wchar_t options[DIALOG_OPTIONS_MAX_COUNT][DIALOG_OPTION_MAX_LENGTH + 1];
    uint8_t option_count;
} DialogContext;

void dialog_init_empty(DialogContext* dialog);

void dialog_init_confirm(DialogContext* dialog,
                         const wchar_t* title,
                         const wchar_t* message,
                         DialogConfirmCallback on_confirm,
                         void* context);

void dialog_init_select(DialogContext* dialog,
                        const wchar_t* title,
                        const wchar_t* message,
                        wchar_t* options[],
                        uint8_t option_count,
                        DialogSelectCallback on_select,
                        DialogSelectResultTextCallback on_result_text,
                        void* context);
