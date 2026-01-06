#include "dialog.h"
#include "core/ui/view.h"
#include "lib/ui/layout_utils.h"
#include "lib/ui/terminal.h"
#include "lib/ui/text.h"
#include "lib/ui/window.h"

#include <assert.h>
#include <stdint.h>

typedef enum {
    DIALOG_WINDOW_TITLE = 0,
    DIALOG_WINDOW_MESSAGE,
    DIALOG_WINDOW_OPTIONS,
} DialogWindow;

#define PREVIOUS_OPTION_NONE -1

void dialog_view_init_data(DialogView* view,
                           FSM* fsm,
                           SessionState* session_state,
                           DialogContext* dialog_context) {
    assert(view != NULL);
    assert(dialog_context != NULL);
    assert(session_state != NULL);

    view->fsm = fsm;
    view->dialog_context = dialog_context;
    view->session_state = session_state;
    view->previous_option = PREVIOUS_OPTION_NONE;
}

void dialog_view_init_windows(void* view_ptr, Arena* arena, Size size) {
    DialogView* view = (DialogView*)view_ptr;
    assert(view != NULL);
    assert(arena != NULL);
    assert(size.width > 0 && size.height > 0);

    Position position = get_centered_position(size, SCREEN_SIZE);

    // Title + Message + Options
    const uint16_t INNER_WINDOWS_COUNT = 3;

    // Aspect ratios
    const uint16_t DIALOG_WIDTH = (uint16_t)((SCREEN_SIZE.width / 4) * 3);
    const uint16_t DIALOG_HEIGHT = (uint16_t)((SCREEN_SIZE.height / 3) * 2);

    window_init(
      &view->dialog,
      arena,
      (Size){ .width = DIALOG_WIDTH, .height = DIALOG_HEIGHT },
      (Position){ .x = (uint16_t)(position.x + (SCREEN_SIZE.width - DIALOG_WIDTH) / 2),
                  .y = (uint16_t)(position.y + (SCREEN_SIZE.height - DIALOG_HEIGHT) / 2) },
      L"",
      (uint8_t)INNER_WINDOWS_COUNT,
      true);

    const uint16_t TITLE_HEIGHT = 3;
    const uint16_t OPTIONS_HEIGHT = 3;
    const uint16_t MESSAGE_HEIGHT =
      (uint16_t)(view->dialog.content_win.size.height - TITLE_HEIGHT - OPTIONS_HEIGHT);

    const uint16_t INNER_WINDOWS_WIDTH = view->dialog.content_win.size.width;

    // Title
    window_add_child(&view->dialog,
                     arena,
                     (Size){ .width = INNER_WINDOWS_WIDTH, .height = TITLE_HEIGHT },
                     (Position){ .x = 0, .y = 0 },
                     L"",
                     0,
                     true);

    // Message
    window_add_child(&view->dialog,
                     arena,
                     (Size){ .width = INNER_WINDOWS_WIDTH, .height = MESSAGE_HEIGHT },
                     (Position){ .x = 0, .y = TITLE_HEIGHT },
                     L"",
                     0,
                     false);

    // Options
    window_add_child(&view->dialog,
                     arena,
                     (Size){ .width = INNER_WINDOWS_WIDTH, .height = OPTIONS_HEIGHT },
                     (Position){ .x = 0, .y = TITLE_HEIGHT + MESSAGE_HEIGHT },
                     L"",
                     view->dialog_context->option_count,
                     false);

    const uint16_t OPTION_WIDTH = INNER_WINDOWS_WIDTH / view->dialog_context->option_count;
    uint16_t option_remainder = INNER_WINDOWS_WIDTH % view->dialog_context->option_count;
    uint16_t total_x_offset = 0;
    for (uint16_t i = 0; i < view->dialog_context->option_count; i++) {
        uint16_t option_i_width = (uint16_t)(OPTION_WIDTH + (option_remainder > 0 ? 1 : 0));
        if (option_remainder > 0) {
            option_remainder--;
        }
        window_add_child(view->dialog.childs[DIALOG_WINDOW_OPTIONS],
                         arena,
                         (Size){ .width = option_i_width, .height = OPTIONS_HEIGHT },
                         (Position){ .x = total_x_offset, .y = 0 },
                         L"",
                         0,
                         true);
        total_x_offset += option_i_width;
    }
}

void dialog_view_draw(void* view_ptr, Arena* frame) {
    DialogView* view = (DialogView*)view_ptr;
    assert(view != NULL);
    assert(frame != NULL);

    // Draw dialog border
    window_draw_border(&view->dialog, (BorderConfig){ .color = TERM_COLOR_WHITE });

    // Draw title
    window_draw_border(view->dialog.childs[DIALOG_WINDOW_TITLE],
                       (BorderConfig){ .color = TERM_COLOR_WHITE });
    TextConfig text_config = (TextConfig){ .vertical_alignment = TEXT_VERTICAL_CENTER,
                                           .horizontal_alignment = TEXT_HORIZONTAL_CENTER,
                                           .absolute = { .x = 0, .y = 0 } };

    werase(view->dialog.childs[DIALOG_WINDOW_TITLE]->content_win.win);
    text_draw(frame,
              view->dialog.childs[DIALOG_WINDOW_TITLE],
              &text_config,
              L"%ls",
              view->dialog_context->title);

    // Draw message
    const ParkTuiWindow* message_window = view->dialog.childs[DIALOG_WINDOW_MESSAGE];
    werase(message_window->content_win.win);
    TextConfig message_text_config =
      (TextConfig){ .vertical_alignment = TEXT_VERTICAL_ABSOLUTE,
                    .horizontal_alignment = TEXT_HORIZONTAL_ABSOLUTE,
                    .wrap = true,
                    .absolute = { .x = 0,
                                  .y = (uint16_t)(message_window->content_win.size.height / 2) } };
    text_draw(frame, message_window, &message_text_config, L"%ls", view->dialog_context->message);

    // Draw options
    werase(view->dialog.childs[DIALOG_WINDOW_OPTIONS]->content_win.win);
    switch (view->dialog_context->kind) {
        case DIALOG_KIND_SELECT:
            for (int i = 0; i < view->dialog_context->option_count; i++) {
                ParkTuiWindow* option_window =
                  view->dialog.childs[DIALOG_WINDOW_OPTIONS]->childs[i];
                window_draw_border(option_window, (BorderConfig){ .color = TERM_COLOR_WHITE });
                text_draw(
                  frame, option_window, &text_config, L"%ls", view->dialog_context->options[i]);
            }
            break;
        case DIALOG_KIND_CONFIRM:
            window_draw_border(view->dialog.childs[DIALOG_WINDOW_OPTIONS]->childs[0],
                               (BorderConfig){ .color = TERM_COLOR_WHITE });
            text_draw(frame,
                      view->dialog.childs[DIALOG_WINDOW_OPTIONS]->childs[0],
                      &text_config,
                      L"ENTER - Confirm");
            break;
        case DIALOG_KIND_EMPTY:
        default:
            assert(false);
    }
}

void dialog_view_replace_option_view_by_confirm(DialogView* view) {
    assert(view != NULL);

    view->previous_option = PREVIOUS_OPTION_NONE;

    ParkTuiWindow* options_window = view->dialog.childs[DIALOG_WINDOW_OPTIONS];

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
                     true);
}

void dialog_view_refresh(void* view_ptr, Arena* frame) {
    DialogView* view = (DialogView*)view_ptr;

    if (view->previous_option != PREVIOUS_OPTION_NONE) {
        ParkTuiWindow* previous_option_window =
          view->dialog.childs[DIALOG_WINDOW_OPTIONS]->childs[view->previous_option];
        window_draw_border(previous_option_window, (BorderConfig){ .color = TERM_COLOR_WHITE });
        TextConfig text_config = (TextConfig){ .vertical_alignment = TEXT_VERTICAL_CENTER,
                                               .horizontal_alignment = TEXT_HORIZONTAL_CENTER,
                                               .absolute = { .x = 0, .y = 0 } };

        werase(previous_option_window->content_win.win);
        text_draw(frame,
                  previous_option_window,
                  &text_config,
                  L"%ls",
                  view->dialog_context->options[view->previous_option]);
    }

    uint8_t selected_option = view->dialog_context->data.select.selected_option;
    ParkTuiWindow* selected_option_window =
      view->dialog.childs[DIALOG_WINDOW_OPTIONS]->childs[selected_option];
    window_draw_border(selected_option_window, (BorderConfig){ .color = TERM_COLOR_GREEN });
    TextConfig text_config = (TextConfig){ .vertical_alignment = TEXT_VERTICAL_CENTER,
                                           .horizontal_alignment = TEXT_HORIZONTAL_CENTER,
                                           .absolute = { .x = 0, .y = 0 } };
    text_draw(frame,
              selected_option_window,
              &text_config,
              L"> %ls <",
              view->dialog_context->options[selected_option]);
}

void dialog_view_cleanup_windows(void* view_ptr) {
    DialogView* view = (DialogView*)view_ptr;
    assert(view != NULL);

    window_destroy(&view->dialog);
}

void dialog_view_handle_input(void* view_ptr, Action* action, bool* needs_redraw, int ch) {
    DialogView* view = (DialogView*)view_ptr;
    assert(view != NULL);
    assert(action != NULL);
    assert(needs_redraw != NULL);

    uint8_t* selected_option = &view->dialog_context->data.select.selected_option;
    DialogContext* dialog = view->dialog_context;
    switch (view->dialog_context->kind) {
        case DIALOG_KIND_SELECT:
            switch (ch) {
                case '\n':
                    dialog->data.select.on_select(
                      view->fsm, dialog->context, dialog->data.select.selected_option);
                    wchar_t result_text[DIALOG_MESSAGE_MAX_LENGTH + 1];

                    dialog->data.select.on_result_text(view->fsm,
                                                       dialog->context,
                                                       dialog->data.select.selected_option,
                                                       result_text,
                                                       DIALOG_MESSAGE_MAX_LENGTH);
                    dialog_init_confirm(dialog, dialog->title, result_text, NULL, dialog->context);
                    dialog_view_replace_option_view_by_confirm(view);
                    action->tag = ACTION_RELOAD_CURRENT;
                    break;
                case KEY_RIGHT:
                case 'l':
                    if (*selected_option < dialog->option_count - 1) {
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
            break;
        case DIALOG_KIND_CONFIRM:
            switch (ch) {
                case '\n':
                    if (dialog->data.confirm.on_confirm != NULL) {
                        dialog->data.confirm.on_confirm(view->fsm, dialog->context);
                    }
                    action->tag = ACTION_TRANSITION_TO;
                    action->data.transition_to.state = STATE_PLAYING;
                    action->data.transition_to.payload.playing.unused = 0;
                    break;
                default:
                    break;
            }
            break;
        case DIALOG_KIND_EMPTY:
        default:
            assert(false);
    }
}
