#include "welcome_view.h"
#include "../ui/text.h"
#include "../utils/math.h"

#include <ncurses.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static const char* welcome_title[] = {
    " /$$$$$$$                     /$$    /$$$$$$$$        /$$",
    "| $$__  $$                   | $$   |__  $$__/       |__/",
    "| $$  \\ $$ /$$$$$$   /$$$$$$ | $$   /$$| $$ /$$   /$$ /$$",
    "| $$$$$$$/|____  $$ /$$__  $$| $$  /$$/| $$| $$  | $$| $$",
    "| $$____/  /$$$$$$$| $$  \\__/| $$$$$$/ | $$| $$  | $$| $$",
    "| $$      /$$__  $$| $$      | $$_  $$ | $$| $$  | $$| $$",
    "| $$     |  $$$$$$$| $$      | $$ \\  $$| $$|  $$$$$$/| $$",
    "|__/      \\_______/|__/      |__/  \\__/|__/ \\______/ |__/",
};
static const char* instruction[] = {
    "Move with UP/DOWN | press ENTER to start",
    "",
};
static const unsigned short int instruction_height = 2;
static const char* copyright = "© Seweryn CZYKINOWSKI | Florian COLLIN | Lilian DUCHANOIS - 2025";
static const unsigned short int welcome_title_count =
  sizeof(welcome_title) / sizeof(welcome_title[0]);
static const unsigned short int welcome_title_height = welcome_title_count;
static const uint8_t nb_levels = LEVEL_DEATH_SENTENCE + 1;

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
    }
    return "";
}

void welcome_view_init(WelcomeView* screen, Size size, Position position) {
    const int gap_between_title_and_prompt = 1;

    // Sticky on top
    window_init(
      &screen->title,
      (Size){ .width = size.width, .height = welcome_title_height + WINDOW_BORDER_WIDTH * 2 },
      (Position){ .x = position.x, .y = position.y },
      (BorderConfig){ .has_border = false, .color = TERM_COLOR_UNUSED },
      "");

    // Sticky under the title
    window_init(
      &screen->instruction,
      (Size){ .width = size.width, .height = instruction_height + WINDOW_BORDER_WIDTH * 2 },
      (Position){ .x = position.x,
                  .y = screen->title.position.y + screen->title.size.height +
                       gap_between_title_and_prompt },
      (BorderConfig){ .has_border = false, .color = TERM_COLOR_WHITE },
      "");

    // Sticky on below
    window_init(
      &screen->copyright,
      (Size){ .width = size.width, .height = 1 + WINDOW_BORDER_WIDTH * 2 },
      (Position){ .x = position.x, .y = position.y + size.height - 1 - WINDOW_BORDER_WIDTH * 2 },
      (BorderConfig){ .has_border = true, .color = TERM_COLOR_WHITE },
      "");

    // Take remain's space
    window_init(
      &screen->prompt,
      (Size){ .width = size.width,
              .height = nb_levels * (1 + WINDOW_BORDER_WIDTH * 2) + WINDOW_BORDER_WIDTH * 2 },
      (Position){ .x = position.x,
                  .y = position.y +
                       ((screen->copyright.position.y - (screen->title.size.height)) -
                        nb_levels * (1 + WINDOW_BORDER_WIDTH * 2) + WINDOW_BORDER_WIDTH * 2) /
                         2 +
                       gap_between_title_and_prompt },
      (BorderConfig){ .has_border = false, .color = TERM_COLOR_UNUSED },
      "");
}

void welcome_view_draw(Arena* arena, const void* view_ptr) {
    const WelcomeView* view = (const WelcomeView*)view_ptr;

    // Draw title window
    window_draw(&view->title);
    TextConfig title_text_config = (TextConfig){ .vertical_alignment = TEXT_VERTICAL_ABSOLUTE,
                                                 .horizontal_alignment = TEXT_HORIZONTAL_CENTER,
                                                 .absolute = { .x = 0, .y = 0 } };
    for (uint16_t i = 0; i < welcome_title_count; i++) {
        title_text_config.absolute.y = i;
        text_draw(arena, &view->title, &title_text_config, "%s", welcome_title[i]);
    }

    // Draw prompt window
    window_draw(&view->prompt);
    welcome_view_update_prompt(arena, view_ptr);

    // Draw instruction window
    window_draw(&view->instruction);
    TextConfig instruction_text_config =
      (TextConfig){ .vertical_alignment = TEXT_VERTICAL_ABSOLUTE,
                    .horizontal_alignment = TEXT_HORIZONTAL_CENTER,
                    .absolute = { .x = 0, .y = 0 } };
    for (uint16_t i = 0; i < 2; i++) {
        instruction_text_config.absolute.y = i;
        text_draw(arena, &view->instruction, &instruction_text_config, "%s", instruction[i]);
    }

    // Draw copyright window
    window_draw(&view->copyright);
    TextConfig copyright_text_config = (TextConfig){ .vertical_alignment = TEXT_VERTICAL_CENTER,
                                                     .horizontal_alignment = TEXT_HORIZONTAL_CENTER,
                                                     .absolute = { .x = 0, .y = 0 } };
    text_draw(arena, &view->copyright, &copyright_text_config, "%s", copyright);
}

void welcome_view_update_prompt(Arena* arena, const void* view_ptr) {
    const WelcomeView* view = (const WelcomeView*)view_ptr;
    wclear(view->prompt.content_win);
    wclear(view->prompt.outer_win);
    wrefresh(view->prompt.content_win);
    wrefresh(view->prompt.outer_win);
    TextConfig prompt_text_config =
      (TextConfig){ .vertical_alignment = TEXT_VERTICAL_ABSOLUTE,
                    .horizontal_alignment = TEXT_HORIZONTAL_CENTER,
                    .absolute = { .x = 0,
                                  .y = (view->prompt.content_size.height / 2 - nb_levels / 2) } };

    unsigned short int max = 0;
    for (LEVEL level = 0; level < nb_levels; level++) {
        max = MAX(max, strlen(level_to_string(level)));
    }

    ParkTuiWindow win;
    char level_string[view->prompt.size.height];
    for (LEVEL level = 0; level < nb_levels; level++) {
        if (view->level == level) {
            snprintf(level_string, view->prompt.size.width - 8, "> %s <", level_to_string(level));
        } else {
            snprintf(level_string, view->prompt.size.width - 8, "%s", level_to_string(level));
        }
        window_init(
          &win,
          (Size){ .width = max + 6 + WINDOW_BORDER_WIDTH * 2,
                  .height = 1 + WINDOW_BORDER_WIDTH * 2 },
          (Position){ .x = view->prompt.position.x + view->prompt.size.width / 2 -
                           (max + 6 + WINDOW_BORDER_WIDTH * 2) / 2,
                      .y = view->prompt.position.y + 1 + level * (1 + WINDOW_BORDER_WIDTH * 2) },
          (BorderConfig){ .has_border = true, .color = TERM_COLOR_WHITE },
          "");
        window_draw(&win);
        text_draw(arena, &win, &prompt_text_config, "%s", level_string);
        prompt_text_config.absolute.y++;
    }
}

void welcome_view_redraw(Arena* arena, const void* view_ptr) {
    (void)view_ptr;
    (void)arena;
    welcome_view_update_prompt(arena, view_ptr);
    return;
}

void welcome_view_cleanup(void* view_ptr) {
    WelcomeView* view = (WelcomeView*)view_ptr;
    window_destroy(&view->title);
    window_destroy(&view->prompt);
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
        case KEY_DOWN:
        case KEY_LEFT:
            if (view->level < nb_levels - 1) {
                view->level++;
            }
            *needs_redraw = true;
            break;
        case KEY_RIGHT:
        case KEY_UP:
            if (view->level > 0) {
                view->level--;
            }
            *needs_redraw = true;
            break;
        default:
            break;
    }
}
