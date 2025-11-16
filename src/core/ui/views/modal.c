#include "modal.h"
#include "core/ui/view.h"
#include "lib/ui/layout_utils.h"
#include "lib/ui/terminal.h"
#include "lib/ui/text.h"
#include "lib/ui/window.h"

#include <assert.h>
#include <stdint.h>

typedef enum {
    MODAL_WINDOW_TITLE = 0,
    MODAL_WINDOW_MESSAGE,
    MODAL_WINDOW_OPTIONS,
} ModalWindow;

#define PREVIOUS_OPTION_NONE -1

void modal_view_replace_option_view_by_confirm(ModalView* view) {
    assert(view != NULL);
    assert(text != NULL);

    ParkTuiWindow* options_window = view->modal.childs[MODAL_WINDOW_OPTIONS];

    // Destroy old windows
    for (int i = 0; i < options_window->nb_child; i++) {
        window_destroy(options_window->childs[i]);
    }

    // Replace by new window
    window_set_child(options_window,
                     NULL,
                     0,
                     options_window->outer_win.size,
                     (Position){ .x = 0, .y = 0 },
                     L"",
                     0,
                     options_window->has_border_padding);
}

void modal_view_init_data(ModalView* view,
                          FSM* fsm,
                          SessionState* session_state,
                          ModalContext* modal_context) {
    assert(view != NULL);
    assert(modal_context != NULL);
    assert(session_state != NULL);

    view->fsm = fsm;
    view->modal_context = modal_context;
    view->session_state = session_state;
    view->previous_option = PREVIOUS_OPTION_NONE;
}

void modal_view_init_windows(void* view_ptr, Arena* arena, Size size) {
    ModalView* view = (ModalView*)view_ptr;
    assert(view != NULL);
    assert(arena != NULL);
    assert(size.width > 0 && size.height > 0);

    Position position = get_centered_position(size, SCREEN_SIZE);

    // Title + Message + Options
    const uint16_t INNER_WINDOWS_COUNT = 3;

    const uint16_t MODAL_WIDTH = SCREEN_SIZE.width * 3 / 4;
    const uint16_t MODAL_HEIGHT = SCREEN_SIZE.height / 3 * 2;
    window_init(&view->modal,
                arena,
                (Size){ .width = MODAL_WIDTH, .height = MODAL_HEIGHT },
                (Position){ .x = position.x + (SCREEN_SIZE.width - MODAL_WIDTH) / 2,
                            .y = position.y + (SCREEN_SIZE.height - MODAL_HEIGHT) / 2 },
                L"",
                INNER_WINDOWS_COUNT,
                true);

    const uint16_t TITLE_HEIGHT = 3;
    const uint16_t OPTIONS_HEIGHT = 3;
    const uint16_t MESSAGE_HEIGHT =
      view->modal.content_win.size.height - TITLE_HEIGHT - OPTIONS_HEIGHT;

    const uint16_t INNER_WINDOWS_WIDTH = view->modal.content_win.size.width;

    // Title
    window_add_child(&view->modal,
                     arena,
                     (Size){ .width = INNER_WINDOWS_WIDTH, .height = TITLE_HEIGHT },
                     (Position){ .x = 0, .y = 0 },
                     L"",
                     0,
                     true);

    // Message
    window_add_child(&view->modal,
                     arena,
                     (Size){ .width = INNER_WINDOWS_WIDTH, .height = MESSAGE_HEIGHT },
                     (Position){ .x = 0, .y = TITLE_HEIGHT },
                     L"",
                     0,
                     false);

    // Options
    window_add_child(&view->modal,
                     arena,
                     (Size){ .width = INNER_WINDOWS_WIDTH, .height = OPTIONS_HEIGHT },
                     (Position){ .x = 0, .y = TITLE_HEIGHT + MESSAGE_HEIGHT },
                     L"",
                     view->modal_context->option_count,
                     false);

    const uint16_t OPTION_WIDTH = INNER_WINDOWS_WIDTH / view->modal_context->option_count;
    for (uint16_t i = 0; i < view->modal_context->option_count; i++) {
        window_add_child(view->modal.childs[MODAL_WINDOW_OPTIONS],
                         arena,
                         (Size){ .width = OPTION_WIDTH, .height = OPTIONS_HEIGHT },
                         (Position){ .x = i * OPTION_WIDTH, .y = 0 },
                         L"",
                         0,
                         true);
    }
}

void modal_view_draw(void* view_ptr, Arena* frame) {
    ModalView* view = (ModalView*)view_ptr;
    assert(view != NULL);
    assert(frame != NULL);

    // Draw modal border
    window_draw_border(&view->modal, (BorderConfig){ .color = TERM_COLOR_WHITE });

    // Draw title
    window_draw_border(view->modal.childs[MODAL_WINDOW_TITLE],
                       (BorderConfig){ .color = TERM_COLOR_WHITE });
    TextConfig text_config = (TextConfig){ .vertical_alignment = TEXT_VERTICAL_CENTER,
                                           .horizontal_alignment = TEXT_HORIZONTAL_CENTER,
                                           .absolute = { .x = 0, .y = 0 } };

    werase(view->modal.childs[MODAL_WINDOW_TITLE]->content_win.win);
    text_draw(frame,
              view->modal.childs[MODAL_WINDOW_TITLE],
              &text_config,
              L"%ls",
              view->modal_context->title);

    // Draw message
    werase(view->modal.childs[MODAL_WINDOW_MESSAGE]->content_win.win);
    text_draw(frame,
              view->modal.childs[MODAL_WINDOW_MESSAGE],
              &text_config,
              L"%ls",
              view->modal_context->message);

    // Draw options
    werase(view->modal.childs[MODAL_WINDOW_OPTIONS]->content_win.win);
    if (view->modal_context->option_count > 0) {
        for (int i = 0; i < view->modal_context->option_count; i++) {
            ParkTuiWindow* option_window = view->modal.childs[MODAL_WINDOW_OPTIONS]->childs[i];
            window_draw_border(option_window, (BorderConfig){ .color = TERM_COLOR_WHITE });
            text_draw(frame, option_window, &text_config, L"%ls", view->modal_context->options[i]);
        }
    } else {
        window_draw_border(view->modal.childs[MODAL_WINDOW_OPTIONS],
                           (BorderConfig){ .color = TERM_COLOR_WHITE });
        text_draw(
          frame, view->modal.childs[MODAL_WINDOW_OPTIONS], &text_config, L"ENTER - Confirm");
    }
}

void modal_view_refresh(void* view_ptr, Arena* frame) {
    ModalView* view = (ModalView*)view_ptr;

    if (view->previous_option != PREVIOUS_OPTION_NONE) {
        ParkTuiWindow* previous_option_window =
          view->modal.childs[MODAL_WINDOW_OPTIONS]->childs[view->previous_option];
        window_draw_border(previous_option_window, (BorderConfig){ .color = TERM_COLOR_WHITE });
        TextConfig text_config = (TextConfig){ .vertical_alignment = TEXT_VERTICAL_CENTER,
                                               .horizontal_alignment = TEXT_HORIZONTAL_CENTER,
                                               .absolute = { .x = 0, .y = 0 } };

        werase(previous_option_window->content_win.win);
        text_draw(frame,
                  previous_option_window,
                  &text_config,
                  L"%ls",
                  view->modal_context->options[view->previous_option]);
    }

    uint8_t selected_option = view->modal_context->data.select.selected_option;
    ParkTuiWindow* selected_option_window =
      view->modal.childs[MODAL_WINDOW_OPTIONS]->childs[selected_option];
    window_draw_border(selected_option_window, (BorderConfig){ .color = TERM_COLOR_GREEN });
    TextConfig text_config = (TextConfig){ .vertical_alignment = TEXT_VERTICAL_CENTER,
                                           .horizontal_alignment = TEXT_HORIZONTAL_CENTER,
                                           .absolute = { .x = 0, .y = 0 } };
    text_draw(frame,
              selected_option_window,
              &text_config,
              L"> %ls <",
              view->modal_context->options[selected_option]);
}

void modal_view_cleanup_windows(void* view_ptr) {
    ModalView* view = (ModalView*)view_ptr;
    assert(view != NULL);

    window_destroy(&view->modal);
}

void modal_view_handle_input(void* view_ptr, Action* action, bool* needs_redraw, int ch) {
    ModalView* view = (ModalView*)view_ptr;
    assert(view != NULL);
    assert(action != NULL);
    assert(needs_redraw != NULL);

    // Handle confirmation
    if (ch == '\n') {
        ModalContext* modal = view->modal_context;
        switch (modal->kind) {
            case MODAL_KIND_CONFIRM:
                if (modal->data.confirm.on_confirm != NULL) {
                    modal->data.confirm.on_confirm(view->fsm, modal->context);
                }
                action->tag = ACTION_TRANSITION_TO;
                action->data.transition_to.state = STATE_PLAYING;
                break;
            case MODAL_KIND_SELECT:
                modal->data.select.on_select(
                  view->fsm, modal->context, modal->data.select.selected_option);
                wchar_t result_text[MODAL_MESSAGE_MAX_LENGTH + 1];

                modal->data.select.on_result_text(
                  modal->data.select.selected_option, result_text, MODAL_MESSAGE_MAX_LENGTH);
                modal_init_confirm(modal, modal->title, result_text, NULL, modal->context);
                modal_view_replace_option_view_by_confirm(view);
                action->tag = ACTION_RELOAD_CURRENT;
                break;
            case MODAL_KIND_EMPTY:
            default:
                assert(false);
        }
        return;
    }

    uint8_t* selected_option = &view->modal_context->data.select.selected_option;
    switch (view->modal_context->kind) {
        case MODAL_KIND_SELECT:
            switch (ch) {
                case KEY_RIGHT:
                case 'l':
                    if (*selected_option < view->modal_context->option_count - 1) {
                        view->previous_option = (int8_t)(*selected_option);
                        (*selected_option)++;
                        *needs_redraw = true;
                    }
                    break;
                case KEY_LEFT:
                case 'h':
                    if (*selected_option > 0) {
                        view->previous_option = (int8_t)(*selected_option);
                        (*selected_option)--;
                        *needs_redraw = true;
                    }
                    break;
            }
        case MODAL_KIND_CONFIRM:
            break;
        case MODAL_KIND_EMPTY:
        default:
            assert(false);
    }
}
