#include "welcome_view.h"
#include "../ui/text.h"
#include "../utils/math.h"

#include <ncurses.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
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
static const char* INSTRUCTION[] = {
    "Move with UP/DOWN | press ENTER to start",
};
static const unsigned short int INSTRUCTION_LINES = 1;
static const char* COPYRIGHT = "©   Florian COLLIN | Seweryn CZYKINOWSKI | Lilian DUCHANOIS - 2025";
static const unsigned short int WELCOME_TITLE_LINES =
  sizeof(WELCOME_TITLE) / sizeof(WELCOME_TITLE[0]);
static const uint8_t NB_LEVELS = LEVEL_DEATH_SENTENCE + 1; // Last enum item + 1
static const char* LEVEL_SELECTED_FORMAT = " > %s < ";
static const int LEVEL_SELECTED_FORMAT_LENGHT = 6;

// CONFIG
// Will be override by the configuration
static const bool LEVEL_BORDER = true; // true: Always border, false: only when selected
static const bool LEVEL_LOOP = false;

void welcome_view_update_prompt(Arena* arena, const void* view_ptr);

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
            return "";
    }
}
void welcome_view_update_prompt(Arena* arena, const void* view_ptr);

void welcome_view_init(WelcomeView* screen, Size size, Position position) {
    const int gap_between_title_and_prompt = 1;

    // Sticky on top
    window_init(
      &screen->win_title,
      (Size){ .width = size.width, .height = WELCOME_TITLE_LINES + WINDOW_BORDER_WIDTH * 2 },
      (Position){ .x = position.x, .y = position.y },
      (BorderConfig){ .has_border = false, .color = TERM_COLOR_UNUSED },
      "");

    // Sticky under the title
    window_init(
      &screen->win_instructions,
      (Size){ .width = size.width, .height = INSTRUCTION_LINES + WINDOW_BORDER_WIDTH * 2 },
      (Position){ .x = position.x,
                  .y = screen->win_title.position.y + screen->win_title.size.height +
                       gap_between_title_and_prompt },
      (BorderConfig){ .has_border = false, .color = TERM_COLOR_WHITE },
      "");

    // Sticky on below
    window_init(
      &screen->win_copyright,
      (Size){ .width = size.width, .height = 1 + WINDOW_BORDER_WIDTH * 2 },
      (Position){ .x = position.x, .y = position.y + size.height - 1 - WINDOW_BORDER_WIDTH * 2 },
      (BorderConfig){ .has_border = true, .color = TERM_COLOR_WHITE },
      "");

    // Take remaining's space
    window_init(
      &screen->win_levels,
      (Size){ .width = size.width,
              .height = NB_LEVELS * (1 + WINDOW_BORDER_WIDTH * 2) + WINDOW_BORDER_WIDTH * 2 },
      (Position){ .x = position.x,
                  .y = position.y +
                       ((screen->win_copyright.position.y - (screen->win_title.size.height)) -
                        NB_LEVELS * (1 + WINDOW_BORDER_WIDTH * 2) + WINDOW_BORDER_WIDTH * 2) /
                         2 +
                       gap_between_title_and_prompt },
      (BorderConfig){ .has_border = false, .color = TERM_COLOR_UNUSED },
      "");
}

void welcome_view_draw(Arena* arena, const void* view_ptr) {
    const WelcomeView* view = (const WelcomeView*)view_ptr;

    // Draw title window
    window_draw(&view->win_title);
    TextConfig title_text_config = (TextConfig){ .vertical_alignment = TEXT_VERTICAL_ABSOLUTE,
                                                 .horizontal_alignment = TEXT_HORIZONTAL_CENTER,
                                                 .absolute = { .x = 0, .y = 0 } };
    for (uint16_t i = 0; i < WELCOME_TITLE_LINES; i++) {
        title_text_config.absolute.y = i;
        text_draw(arena, &view->win_title, &title_text_config, "%s", WELCOME_TITLE[i]);
    }

    // Draw prompt window
    window_draw(&view->win_levels);
    welcome_view_update_prompt(arena, view_ptr);

    // Draw instruction window
    window_draw(&view->win_instructions);
    TextConfig instruction_text_config =
      (TextConfig){ .vertical_alignment = TEXT_VERTICAL_ABSOLUTE,
                    .horizontal_alignment = TEXT_HORIZONTAL_CENTER,
                    .absolute = { .x = 0, .y = 0 } };
    for (uint16_t i = 0; i < INSTRUCTION_LINES; i++) {
        instruction_text_config.absolute.y = i;
        text_draw(arena, &view->win_instructions, &instruction_text_config, "%s", INSTRUCTION[i]);
    }

    // Draw copyright window
    window_draw(&view->win_copyright);
    TextConfig copyright_text_config = (TextConfig){ .vertical_alignment = TEXT_VERTICAL_CENTER,
                                                     .horizontal_alignment = TEXT_HORIZONTAL_CENTER,
                                                     .absolute = { .x = 0, .y = 0 } };
    text_draw(arena, &view->win_copyright, &copyright_text_config, "%s", COPYRIGHT);
}

void welcome_view_update_prompt(Arena* arena, const void* view_ptr) {
    const WelcomeView* view = (const WelcomeView*)view_ptr;
    wclear(view->win_levels.content_win);
    wclear(view->win_levels.outer_win);
    wrefresh(view->win_levels.content_win);
    wrefresh(view->win_levels.outer_win);
    TextConfig prompt_text_config = (TextConfig){
        .vertical_alignment = TEXT_VERTICAL_ABSOLUTE,
        .horizontal_alignment = TEXT_HORIZONTAL_CENTER,
        .absolute = { .x = 0, .y = (view->win_levels.content_size.height / 2 - NB_LEVELS / 2) }
    };

    unsigned short int max = 0;
    for (LEVEL level = 0; level < NB_LEVELS; level++) {
        max = MAX(max, strlen(level_to_string(level)));
    }

    ParkTuiWindow win;
    char level_string[view->win_levels.size.width];
    bool border;
    for (LEVEL level = 0; level < NB_LEVELS; level++) {
        if (view->level == level) {
            snprintf(level_string,
                     view->win_levels.size.width - LEVEL_SELECTED_FORMAT_LENGHT -
                       WINDOW_BORDER_WIDTH * 2,
                     LEVEL_SELECTED_FORMAT,
                     level_to_string(level));
            border = true;
        } else {
            snprintf(level_string, view->win_levels.size.width - 8, "%s", level_to_string(level));
            border = false;
        }
        window_init(
          &win,
          (Size){ .width = max + LEVEL_SELECTED_FORMAT_LENGHT + WINDOW_BORDER_WIDTH * 2,
                  .height = 1 + WINDOW_BORDER_WIDTH * 2 },
          (Position){ .x = view->win_levels.position.x + view->win_levels.size.width / 2 -
                           (max + LEVEL_SELECTED_FORMAT_LENGHT + WINDOW_BORDER_WIDTH * 2) / 2,
                      .y =
                        view->win_levels.position.y + 1 + level * (1 + WINDOW_BORDER_WIDTH * 2) },
          (BorderConfig){ .has_border = LEVEL_BORDER ? true : border, .color = TERM_COLOR_WHITE },
          "");
        window_draw(&win);
        text_draw(arena, &win, &prompt_text_config, "%s", level_string);
        prompt_text_config.absolute.y++;
    }
}

void welcome_view_redraw(Arena* arena, const void* view_ptr) {
    welcome_view_update_prompt(arena, view_ptr);
    return;
}

void welcome_view_cleanup(void* view_ptr) {
    WelcomeView* view = (WelcomeView*)view_ptr;
    window_destroy(&view->win_title);
    window_destroy(&view->win_levels);
    window_destroy(&view->win_instructions);
    window_destroy(&view->win_copyright);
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
            if (LEVEL_LOOP) {
                view->level = ++view->level % NB_LEVELS;
            } else if (view->level < NB_LEVELS - 1) {
                view->level++;
            }
            *needs_redraw = true;
            break;
        case KEY_LEFT:
        case KEY_UP:
        case 'k':
        case 'h':
            if (LEVEL_LOOP) {
                view->level = --view->level % NB_LEVELS;
            } else if (view->level > 0) {
                view->level--;
            }
            *needs_redraw = true;
            break;
        default:
            break;
    }
}
