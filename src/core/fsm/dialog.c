#include "dialog.h"

#include <assert.h>
#include <string.h>
#include <wchar.h>

void dialog_init_empty(DialogContext* dialog) {
    assert(dialog != NULL);

    dialog->kind = DIALOG_KIND_EMPTY;
    dialog->context = NULL;
}

void dialog_init_confirm(DialogContext* dialog,
                         const wchar_t* title,
                         const wchar_t* message,
                         DialogConfirmCallback on_confirm,
                         void* context) {
    assert(dialog != NULL);
    assert(title != NULL);
    assert(message != NULL);

    dialog->context = context;
    dialog->kind = DIALOG_KIND_CONFIRM;
    dialog->option_count = 1;
    dialog->data.confirm.on_confirm = on_confirm;
    dialog->data.select.selected_option = 0;
    wcsncpy(dialog->options[0], L"ENTER - CONFIRM", DIALOG_OPTION_MAX_LENGTH);
    wcsncpy(dialog->title, title, DIALOG_TITLE_MAX_LENGTH);
    wcsncpy(dialog->message, message, DIALOG_MESSAGE_MAX_LENGTH);
}

void dialog_init_select(DialogContext* dialog,
                        const wchar_t* title,
                        const wchar_t* message,
                        wchar_t* options[],
                        uint8_t option_count,
                        DialogSelectCallback on_select,
                        DialogSelectResultTextCallback on_result_text,
                        void* context) {
    assert(dialog != NULL);
    assert(title != NULL);
    assert(message != NULL);
    assert(options != NULL);
    assert(option_count > 1);
    assert(on_select != NULL);
    assert(on_result_text != NULL);

    dialog->context = context;
    dialog->kind = DIALOG_KIND_SELECT;
    dialog->data.select.on_select = on_select;
    dialog->data.select.on_result_text = on_result_text;
    dialog->data.select.selected_option = 0;
    wcsncpy(dialog->title, title, DIALOG_TITLE_MAX_LENGTH);
    wcsncpy(dialog->message, message, DIALOG_MESSAGE_MAX_LENGTH);
    dialog->option_count = option_count;
    for (int i = 0; i < option_count; i++) {
        wcsncpy(dialog->options[i], options[i], DIALOG_OPTION_MAX_LENGTH);
    }
}
