#include "welcome.h"
#include "core/config/level.h"
#include "core/fsm/states.h"
#include "core/ui/view.h"
#include "lib/ui/layout_utils.h"
#include "lib/ui/text.h"
#include "lib/ui/window.h"
#include "lib/utils/math.h"

#include "lib/ncurses_portable/ncurses_portable.h"
#include <assert.h>
#include <curses.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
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
  L"©   Florian COLLIN | Seweryn CZYKINOWSKI | Lilian DUCHANOIS - 2025";
static const unsigned short int WELCOME_TITLE_LINES =
  sizeof(WELCOME_TITLE) / sizeof(WELCOME_TITLE[0]);
static const uint8_t NB_LEVELS = LEVEL_DEATH_SENTENCE + 1; // Last enum item + 1
static const wchar_t LEVEL_SELECTED_FORMAT[] = L"> %ls <";
static const size_t LEVEL_SELECTED_FORMAT_LENGTH =
  sizeof(LEVEL_SELECTED_FORMAT) / sizeof(wchar_t) - 1;

void welcome_view_init_data(WelcomeView* view, Level* current_level) {
    view->current_level = current_level;
    view->previous_level = LEVEL_NONE;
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
                (Size){ .width = SCREEN_SIZE.width, .height = 1 + WINDOW_BORDER_WIDTH * 2 },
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
    window_init(
      &view->levels,
      arena,
      (Size){
        .width = SCREEN_SIZE.width,
        .height = view->copyright.outer_win.position.y -
                  (view->instructions.outer_win.position.y +
                   view->instructions.outer_win.size.height + GAP_BETWEEN_TITLE_AND_PROMPT),
      },
      (Position){ .x = position.x,
                  .y = view->instructions.outer_win.position.y +
                       view->instructions.outer_win.size.height + GAP_BETWEEN_TITLE_AND_PROMPT },
      L"",
      NB_LEVELS,
      false);

    uint16_t max = 0;
    for (Level level = 0; level < NB_LEVELS; level++) {
        max = MAX(max, (uint16_t)wcslen(level_to_string(level)));
    }

    uint16_t start_level =
      (view->levels.outer_win.size.height - NB_LEVELS * (1 + WINDOW_BORDER_WIDTH * 2)) / 2;
    for (Level level = 0; level < NB_LEVELS; level++) {
        window_add_child(
          &view->levels,
          arena,
          (Size){ .width = max + LEVEL_SELECTED_FORMAT_LENGTH + WINDOW_BORDER_WIDTH * 2,
                  .height = 1 + WINDOW_BORDER_WIDTH * 2 },
          (Position){ .x = view->levels.content_win.size.width / 2 -
                           (max + LEVEL_SELECTED_FORMAT_LENGTH + WINDOW_BORDER_WIDTH * 2) / 2,
                      .y = start_level + (uint16_t)level * (1 + WINDOW_BORDER_WIDTH * 2) },
          L"",
          0,
          true);
    }
}

void welcome_view_draw(void* view_ptr, Arena* frame) {
    const WelcomeView* view = (const WelcomeView*)view_ptr;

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
    TextConfig level_text_config = (TextConfig){ .vertical_alignment = TEXT_VERTICAL_CENTER,
                                                 .horizontal_alignment = TEXT_HORIZONTAL_CENTER,
                                                 .absolute = { .x = 0, .y = 0 } };
    for (int child = 0; child < NB_LEVELS; child++) {
        window_draw_border(view->levels.childs[child], (BorderConfig){ .color = TERM_COLOR_WHITE });
        text_draw(frame,
                  view->levels.childs[child],
                  &level_text_config,
                  L"%ls",
                  level_to_string((Level)child));
    }
}

void welcome_view_refresh(void* view_ptr, Arena* frame) {
    const WelcomeView* view = (const WelcomeView*)view_ptr;
    TextConfig level_text_config = (TextConfig){
        .vertical_alignment = TEXT_VERTICAL_CENTER,
        .horizontal_alignment = TEXT_HORIZONTAL_CENTER,
        .absolute = { .x = 0, .y = (view->levels.content_win.size.height / 2 - NB_LEVELS / 2) }
    };

    Level current_level = *view->current_level;
    wchar_t* level_string = arena_alloc(
      frame, sizeof(wchar_t) * view->levels.childs[current_level]->content_win.size.width);
    swprintf(level_string,
             view->levels.childs[current_level]->content_win.size.width,
             LEVEL_SELECTED_FORMAT,
             level_to_string(current_level));
    window_draw_border(view->levels.childs[current_level],
                       (BorderConfig){ .color = TERM_COLOR_MAGENTA });
    text_draw(frame, view->levels.childs[current_level], &level_text_config, L"%ls", level_string);

    Level previous_level = view->previous_level;
    if (previous_level != LEVEL_NONE) {
        ParkTuiWindow* previous_level_window = view->levels.childs[previous_level];
        werase(previous_level_window->content_win.win);
        window_draw_border(previous_level_window, (BorderConfig){ .color = TERM_COLOR_WHITE });
        text_draw(frame,
                  previous_level_window,
                  &level_text_config,
                  L"%ls",
                  level_to_string(previous_level));
    }
}

void welcome_view_cleanup_windows(void* view_ptr) {
    WelcomeView* view = (WelcomeView*)view_ptr;
    window_destroy(&view->title);
    window_destroy(&view->instructions);
    window_destroy(&view->levels);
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
        case KEY_RIGHT:
        case KEY_DOWN:
        case 'j':
        case 'l':
            if ((int)*view->current_level < NB_LEVELS - 1) {
                view->previous_level = *view->current_level;
                (*view->current_level)++;
                *needs_redraw = true;
            }
            break;
        case KEY_LEFT:
        case KEY_UP:
        case 'k':
        case 'h':
            if (*view->current_level > 0) {
                view->previous_level = *view->current_level;
                (*view->current_level)--;
                *needs_redraw = true;
            }
            break;
        default:
            break;
    }
}
