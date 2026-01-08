#include "pause.h"
#include "core/fsm/states.h"
#include "core/ui/view.h"
#include "lib/ui/layout_utils.h"
#include "lib/ui/text.h"
#include <assert.h>
#include <string.h>

static const wchar_t* PAUSE_TITLE[] = {
    L" /$$$$$$$   /$$$$$$  /$$   /$$  /$$$$$$  /$$$$$$$$ /$$$$$$$ ",
    L"| $$__  $$ /$$__  $$| $$  | $$ /$$__  $$| $$_____/| $$__  $$",
    L"| $$  \\ $$| $$  \\ $$| $$  | $$| $$  \\__/| $$      | $$  \\ $$",
    L"| $$$$$$$/| $$$$$$$$| $$  | $$|  $$$$$$ | $$$$$   | $$  | $$",
    L"| $$____/ | $$__  $$| $$  | $$ \\____  $$| $$__/   | $$  | $$",
    L"| $$      | $$  | $$| $$  | $$ /$$  \\ $$| $$      | $$  | $$",
    L"| $$      | $$  | $$|  $$$$$$/|  $$$$$$/| $$$$$$$$| $$$$$$$/",
    L"|__/      |__/  |__/ \\______/  \\______/ |________/|_______/ ",
};
static const unsigned short int PAUSE_TITLE_LINES = sizeof(PAUSE_TITLE) / sizeof(PAUSE_TITLE[0]);

const wchar_t* get_pause_option_string(void* context, PauseOption option) {
    (void)context;
    switch (option) {
        case PAUSE_OPTION_RESUME:
            return L"RESUME";
        case PAUSE_OPTION_ABANDON_SESSION:
            return L"ABANDON SESSION";
        case PAUSE_OPTION_QUIT:
            return L"QUIT";
        default:
            return NULL;
    }
}

void pause_view_init_data(PauseView* view, SessionStatus* session_status) {
    view->selected_option = PAUSE_OPTION_RESUME;
    menu_select_init_data(&view->option_select,
                          &view->selected_option,
                          NB_PAUSE_OPTIONS,
                          TERM_COLOR_MAGENTA,
                          get_pause_option_string,
                          NULL);
    view->session_status = session_status;
}

void pause_view_init_windows(void* view_ptr, Arena* arena, Size size) {

    PauseView* view = (PauseView*)view_ptr;
    Position position = get_centered_position(size, SCREEN_SIZE);

    const uint16_t TOP_PADDING = 5;

    window_init(&view->title,
                arena,
                (Size){ .width = SCREEN_SIZE.width, .height = PAUSE_TITLE_LINES },
                (Position){ .x = position.x, .y = position.y + TOP_PADDING },
                L"",
                0,
                false);

    const uint16_t OPTION_START_Y = position.y + window_get_bottom_height(&view->title);
    const uint16_t OPTION_HEIGHT =
      (uint16_t)((SCREEN_SIZE.height - window_get_bottom_height(&view->title)) / 2);
    menu_select_init_windows(&view->option_select,
                             arena,
                             (Size){ .width = SCREEN_SIZE.width, .height = OPTION_HEIGHT },
                             (Position){ .x = position.x, .y = OPTION_START_Y });
}

void pause_view_draw(void* view_ptr, Arena* frame) {
    PauseView* view = (PauseView*)view_ptr;

    // Draw title window
    TextConfig title_text_config = (TextConfig){ .vertical_alignment = TEXT_VERTICAL_ABSOLUTE,
                                                 .horizontal_alignment = TEXT_HORIZONTAL_CENTER,
                                                 .absolute = { .x = 0, .y = 0 } };
    for (uint16_t i = 0; i < PAUSE_TITLE_LINES; i++) {
        title_text_config.absolute.y = i;
        text_draw(frame, &view->title, &title_text_config, L"%ls", PAUSE_TITLE[i]);
    }

    menu_select_draw(&view->option_select, frame);
}

void pause_view_refresh(void* view_ptr, Arena* frame) {
    PauseView* view = (PauseView*)view_ptr;

    menu_select_refresh(&view->option_select, frame);
}

void pause_view_cleanup_windows(void* view_ptr) {
    PauseView* view = (PauseView*)view_ptr;
    window_destroy(&view->title);
    menu_select_cleanup(&view->option_select);
}

void pause_view_handle_input(void* view_ptr, Action* action, bool* needs_redraw, int ch) {
    PauseView* view = (PauseView*)view_ptr;
    switch (ch) {
        case '\n':
            action->tag = ACTION_TRANSITION_TO;
            switch ((PauseOption)view->selected_option) {
                case PAUSE_OPTION_RESUME:
                    action->data.transition_to.state = STATE_PLAYING;
                    break;
                case PAUSE_OPTION_ABANDON_SESSION:
                    *view->session_status = SESSION_STATUS_LOST;
                    action->tag = ACTION_TRANSITION_TO;
                    action->data.transition_to.state = STATE_FINISHED;
                    break;
                case PAUSE_OPTION_QUIT:
                    action->tag = ACTION_QUIT;
                    break;
                default:
                    assert(false);
            }
            break;
        default:
            if (menu_select_handle_input(&view->option_select, ch)) {
                *needs_redraw = true;
            }
            break;
    }
}
