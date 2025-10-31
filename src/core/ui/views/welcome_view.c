#include "welcome_view.h"
#include "core/ui/view.h"
#include "lib/ui/layout_utils.h"
#include "lib/ui/text.h"
#include "lib/utils/math.h"

#include <ncurses.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

static const char* WELCOME_TITLE[] = {
    " /$$$$$$$                     /$$    /$$$$$$$$        /$$",
    "| $$__  $$                   | $$   |__  $$__/       |__/",
    "| $$  \\ $$ /$$$$$$   /$$$$$$ | $$   /$$| $$ /$$   /$$ /$$",
    "| $$$$$$$/|____  $$ /$$__  $$| $$  /$$/| $$| $$  | $$| $$",
    "| $$____/  /$$$$$$$| $$  \\__/| $$$$$$/ | $$| $$  | $$| $$",
    "| $$      /$$__  $$| $$      | $$_  $$ | $$| $$  | $$| $$",
    "| $$     |  $$$$$$$| $$      | $$ \\  $$| $$|  $$$$$$/| $$",
    "|__/      \\_______/|__/      |__/  \\__/|__/ \\______/ |__/",
};
static const char* INSTRUCTION = "Move with UP/DOWN | press ENTER to start";
static const char* COPYRIGHT = "©   Florian COLLIN | Seweryn CZYKINOWSKI | Lilian DUCHANOIS - 2025";
static const unsigned short int WELCOME_TITLE_LINES =
  sizeof(WELCOME_TITLE) / sizeof(WELCOME_TITLE[0]);
static const uint8_t NB_LEVELS = LEVEL_DEATH_SENTENCE + 1; // Last enum item + 1
static const char* LEVEL_SELECTED_FORMAT = " > %s < ";
static const int LEVEL_SELECTED_FORMAT_LENGHT = 6;

const char* level_to_string(LEVEL level) {
    switch (level) {
        case LEVEL_NORMAL:
            return "NORMAL";
        case LEVEL_NIGHTMARE:
            return "NIGHTMARE";
        case LEVEL_HELL:
            return "HELL";
        case LEVEL_DEATH_SENTENCE:
            return "DEATH SENTENCE";
        default:
            return NULL;
    }
}

void welcome_view_init_data(WelcomeView* view) {
    view->level = LEVEL_NORMAL;
}

void welcome_view_init_windows(void* view_ptr, Arena* arena, Size size) {
    const int GAP_BETWEEN_TITLE_AND_PROMPT = 1;

    WelcomeView* view = (WelcomeView*)view_ptr;
    Position position = get_centered_position(size, SCREEN_SIZE);

    // TITLE SECTION | STICK TO TOP
    window_init(
      &view->title,
      arena,
      (Size){ .width = SCREEN_SIZE.width, .height = WELCOME_TITLE_LINES + WINDOW_BORDER_WIDTH * 2 },
      (Position){ .x = position.x, .y = position.y },
      "",
      0,
      false);

    // INSTRUCTIONS SECTION | STICK UNDER THE TITLE
    window_init(&view->instructions,
                arena,
                (Size){ .width = SCREEN_SIZE.width, .height = 1 + WINDOW_BORDER_WIDTH * 2 },
                (Position){ .x = position.x,
                            .y = view->title.outer_win.position.y +
                                 view->title.outer_win.size.height + GAP_BETWEEN_TITLE_AND_PROMPT },
                "",
                0,
                false);

    // COPYRIGHT SECTION | STICK TO BOTTOM
    window_init(&view->copyright,
                arena,
                (Size){ .width = SCREEN_SIZE.width, .height = 1 + WINDOW_BORDER_WIDTH * 2 },
                (Position){ .x = position.x,
                            .y = position.y + SCREEN_SIZE.height - 1 - WINDOW_BORDER_WIDTH * 2 },
                "",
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
      "",
      NB_LEVELS,
      false);

    unsigned short int max = 0;
    for (LEVEL level = 0; level < NB_LEVELS; level++) {
        max = MAX(max, strlen(level_to_string(level)));
    }

    int start_level =
      (view->levels.outer_win.size.height - NB_LEVELS * (1 + WINDOW_BORDER_WIDTH * 2)) / 2;
    for (LEVEL level = 0; level < NB_LEVELS; level++) {
        window_add_child(
          &view->levels,
          arena,
          (Size){ .width = max + LEVEL_SELECTED_FORMAT_LENGHT + WINDOW_BORDER_WIDTH * 2,
                  .height = 1 + WINDOW_BORDER_WIDTH * 2 },
          (Position){ .x = view->levels.content_win.size.width / 2 -
                           (max + LEVEL_SELECTED_FORMAT_LENGHT + WINDOW_BORDER_WIDTH * 2) / 2,
                      .y = start_level + level * (1 + WINDOW_BORDER_WIDTH * 2) },
          "",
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
        text_draw(frame, &view->title, &title_text_config, "%s", WELCOME_TITLE[i]);
    }

    // Draw instruction window
    TextConfig instruction_text_config =
      (TextConfig){ .vertical_alignment = TEXT_VERTICAL_ABSOLUTE,
                    .horizontal_alignment = TEXT_HORIZONTAL_CENTER,
                    .absolute = { .x = 0, .y = 0 } };
    text_draw(frame, &view->instructions, &instruction_text_config, "%s", INSTRUCTION);

    // Draw copyright window
    window_draw_border(&view->copyright, (BorderConfig){ .color = TERM_COLOR_WHITE });
    TextConfig copyright_text_config = (TextConfig){ .vertical_alignment = TEXT_VERTICAL_CENTER,
                                                     .horizontal_alignment = TEXT_HORIZONTAL_CENTER,
                                                     .absolute = { .x = 0, .y = 0 } };
    text_draw(frame, &view->copyright, &copyright_text_config, "%s", COPYRIGHT);
}

void welcome_view_refresh(void* view_ptr, Arena* frame) {
    const WelcomeView* view = (const WelcomeView*)view_ptr;
    TextConfig prompt_text_config = (TextConfig){
        .vertical_alignment = TEXT_VERTICAL_ABSOLUTE,
        .horizontal_alignment = TEXT_HORIZONTAL_CENTER,
        .absolute = { .x = 0, .y = (view->levels.content_win.size.height / 2 - NB_LEVELS / 2) }
    };

    ArenaSnapshotSize snapshot = arena_snapshot(frame);
    char* level_string = arena_alloc(
      frame, (size_t)(view->levels.outer_win.size.width - LEVEL_SELECTED_FORMAT_LENGHT));
    bool selected;
    for (int child = 0; child < NB_LEVELS; child++) {
        if (view->level == child) {
            selected = true;
            snprintf(level_string,
                     view->levels.outer_win.size.width - LEVEL_SELECTED_FORMAT_LENGHT -
                       WINDOW_BORDER_WIDTH * 2,
                     LEVEL_SELECTED_FORMAT,
                     level_to_string(child));
        } else {
            selected = false;
            snprintf(level_string,
                     view->levels.outer_win.size.width - LEVEL_SELECTED_FORMAT_LENGHT - 2,
                     "%s",
                     level_to_string(child));
        }

        wclear(view->levels.childs[child]->content_win.win);
        wclear(view->levels.childs[child]->outer_win.win);
        wrefresh(view->levels.childs[child]->content_win.win);
        wrefresh(view->levels.childs[child]->outer_win.win);

        window_draw_border(
          view->levels.childs[child],
          (BorderConfig){ .color = (selected) ? TERM_COLOR_MAGENTA : TERM_COLOR_WHITE });
        text_draw(frame, view->levels.childs[child], &prompt_text_config, "%s", level_string);
        prompt_text_config.absolute.y++;
    }
    arena_restore(frame, snapshot);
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
            action->tag = ACTION_CHANGE_SCREEN;
            action->data.change_screen.screen = SCREEN_GAME;
            break;
        case 'q':
            action->tag = ACTION_QUIT;
            break;
        case KEY_RIGHT:
        case KEY_DOWN:
        case 'j':
        case 'l':
            if (view->level < NB_LEVELS - 1) {
                view->level++;
            }
            *needs_redraw = true;
            break;
        case KEY_LEFT:
        case KEY_UP:
        case 'k':
        case 'h':
            if (view->level > 0) {
                view->level--;
            }
            *needs_redraw = true;
            break;
        default:
            break;
    }
}
