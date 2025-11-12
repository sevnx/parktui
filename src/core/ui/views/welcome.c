#include "welcome.h"
#include "core/config/level.h"
#include "core/fsm/states.h"
#include "core/ui/components/menu_select.h"
#include "core/ui/view.h"
#include "lib/ui/layout_utils.h"
#include "lib/ui/text.h"
#include "lib/ui/window.h"

#include "lib/ncurses/ncurses_portable.h"
#include <assert.h>
#include <curses.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <wchar.h>

static const wchar_t* WELCOME_TITLE[] = {
    L" /$$$$$$$                     /$$    /$$$$$$$$        /$$",
    L"| $$__  $$                   | $$   |__  $$__/       |__/",
    L"| $$  \\ $$ /$$$$$$   /$$$$$$ | $$   /$$| $$ /$$   /$$ /$$",
    L"| $$$$$$$/|____  $$ /$$__  $$| $$  /$$/| $$| $$  | $$| $$",
    L"| $$____/  /$$$$$$$| $$  \\__/| $$$$$$/ | $$| $$  | $$| $$",
    L"| $$      /$$__  $$| $$      | $$_  $$ | $$| $$  | $$| $$",
    L"| $$     |  $$$$$$$| $$      | $$ \\  $$| $$|  $$$$$$/| $$",
    L"|__/      \\_______/|__/      |__/  \\__/|__/ \\______/ |__/",
};
static const wchar_t* INSTRUCTION = L"Move with UP/DOWN | press ENTER to start";
static const wchar_t* COPYRIGHT =
  L"© Florian COLLIN | Seweryn CZYKINOWSKI | Lilian DUCHANOIS - 2025";
static const unsigned short int WELCOME_TITLE_LINES =
  sizeof(WELCOME_TITLE) / sizeof(WELCOME_TITLE[0]);
static const uint8_t NB_LEVELS = LEVEL_DEATH_SENTENCE + 1; // Last enum item + 1

void welcome_view_init_data(WelcomeView* view, Level* current_level) {
    menu_select_init_data(
      &view->level_select, current_level, NB_LEVELS, TERM_COLOR_MAGENTA, level_to_string);
}

void welcome_view_init_windows(void* view_ptr, Arena* arena, Size size) {
    const uint16_t GAP_BETWEEN_TITLE_AND_PROMPT = 1;

    WelcomeView* view = (WelcomeView*)view_ptr;
    Position position = get_centered_position(size, SCREEN_SIZE);

    // TITLE SECTION | STICK TO TOP
    window_init(
      &view->title,
      arena,
      (Size){ .width = SCREEN_SIZE.width, .height = WELCOME_TITLE_LINES + WINDOW_BORDER_WIDTH * 2 },
      (Position){ .x = position.x, .y = position.y },
      L"",
      0,
      false);

    // INSTRUCTIONS SECTION | STICK UNDER THE TITLE
    window_init(&view->instructions,
                arena,
                (Size){ .width = SCREEN_SIZE.width, .height = 1 },
                (Position){ .x = position.x,
                            .y = view->title.outer_win.position.y +
                                 view->title.outer_win.size.height + GAP_BETWEEN_TITLE_AND_PROMPT },
                L"",
                0,
                false);

    // COPYRIGHT SECTION | STICK TO BOTTOM
    window_init(&view->copyright,
                arena,
                (Size){ .width = SCREEN_SIZE.width, .height = 1 + WINDOW_BORDER_WIDTH * 2 },
                (Position){ .x = position.x,
                            .y = position.y + SCREEN_SIZE.height - 1 - WINDOW_BORDER_WIDTH * 2 },
                L"",
                0,
                true);

    // LEVELS SECTION | REMAINING SPACE
    const uint16_t level_select_height =
      view->copyright.outer_win.position.y - view->instructions.outer_win.position.y;

    menu_select_init_windows(
      &view->level_select,
      arena,
      (Size){ .width = SCREEN_SIZE.width, .height = level_select_height },
      (Position){ .x = position.x, .y = view->instructions.outer_win.position.y + 1 });
}

void welcome_view_draw(void* view_ptr, Arena* frame) {
    WelcomeView* view = (WelcomeView*)view_ptr;

    // Draw title window
    TextConfig title_text_config = (TextConfig){ .vertical_alignment = TEXT_VERTICAL_ABSOLUTE,
                                                 .horizontal_alignment = TEXT_HORIZONTAL_CENTER,
                                                 .absolute = { .x = 0, .y = 0 } };
    for (uint16_t i = 0; i < WELCOME_TITLE_LINES; i++) {
        title_text_config.absolute.y = i;
        text_draw(frame, &view->title, &title_text_config, L"%ls", WELCOME_TITLE[i]);
    }

    // Draw instruction window
    TextConfig instruction_text_config =
      (TextConfig){ .vertical_alignment = TEXT_VERTICAL_ABSOLUTE,
                    .horizontal_alignment = TEXT_HORIZONTAL_CENTER,
                    .absolute = { .x = 0, .y = 0 } };
    text_draw(frame, &view->instructions, &instruction_text_config, L"%ls", INSTRUCTION);

    // Draw copyright window
    window_draw_border(&view->copyright, (BorderConfig){ .color = TERM_COLOR_WHITE });
    TextConfig copyright_text_config = (TextConfig){ .vertical_alignment = TEXT_VERTICAL_CENTER,
                                                     .horizontal_alignment = TEXT_HORIZONTAL_CENTER,
                                                     .absolute = { .x = 0, .y = 0 } };
    text_draw(frame, &view->copyright, &copyright_text_config, L"%ls", COPYRIGHT);

    // Draw base level windows
    menu_select_draw(&view->level_select, frame);
}

void welcome_view_refresh(void* view_ptr, Arena* frame) {
    WelcomeView* view = (WelcomeView*)view_ptr;

    menu_select_refresh(&view->level_select, frame);
}

void welcome_view_cleanup_windows(void* view_ptr) {
    WelcomeView* view = (WelcomeView*)view_ptr;
    window_destroy(&view->title);
    window_destroy(&view->instructions);
    menu_select_cleanup(&view->level_select);
    window_destroy(&view->copyright);
}

void welcome_view_handle_input(void* view_ptr, Action* action, bool* needs_redraw, int ch) {
    WelcomeView* view = (WelcomeView*)view_ptr;
    switch (ch) {
        case '\n':
            action->tag = ACTION_TRANSITION_TO;
            action->data.transition_to.state = STATE_PLAYING;
            break;
        case 'q':
            action->tag = ACTION_QUIT;
            break;
        default:
            if (menu_select_handle_input(&view->level_select, ch)) {
                *needs_redraw = true;
            }
            break;
    }
}
