#include "modal.h"

#include <assert.h>
#include <string.h>
#include <wchar.h>

void modal_init_empty(ModalContext* modal) {
    assert(modal != NULL);

    modal->kind = MODAL_KIND_EMPTY;
    modal->data.empty.unused = 0;
    modal->context = NULL;
}

void modal_init_confirm(ModalContext* modal,
                        const wchar_t* title,
                        const wchar_t* message,
                        ModalConfirmCallback on_confirm,
                        void* context) {
    assert(modal != NULL);
    assert(title != NULL);
    assert(message != NULL);

    modal->context = context;
    modal->kind = MODAL_KIND_CONFIRM;
    modal->option_count = 1;
    modal->data.confirm.on_confirm = on_confirm;
    modal->data.select.selected_option = 0;
    wcsncpy(modal->options[0], L"ENTER - CONFIRM", MODAL_OPTION_MAX_LENGTH);
    wcsncpy(modal->title, title, MODAL_TITLE_MAX_LENGTH);
    wcsncpy(modal->message, message, MODAL_MESSAGE_MAX_LENGTH);
}

void modal_init_select(ModalContext* modal,
                       const wchar_t* title,
                       const wchar_t* message,
                       wchar_t* options[],
                       uint8_t option_count,
                       ModalSelectCallback on_select,
                       ModalSelectResultTextCallback on_result_text,
                       void* context) {
    assert(modal != NULL);
    assert(title != NULL);
    assert(message != NULL);
    assert(options != NULL);
    assert(option_count > 0);
    assert(on_select != NULL);

    modal->context = context;
    modal->kind = MODAL_KIND_SELECT;
    modal->data.select.on_select = on_select;
    modal->data.select.on_result_text = on_result_text;
    modal->data.select.selected_option = 0;
    wcsncpy(modal->title, title, MODAL_TITLE_MAX_LENGTH);
    wcsncpy(modal->message, message, MODAL_MESSAGE_MAX_LENGTH);
    modal->option_count = option_count;
    for (int i = 0; i < option_count; i++) {
        wcsncpy(modal->options[i], options[i], MODAL_OPTION_MAX_LENGTH);
    }
}
