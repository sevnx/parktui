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
static const bool LEVEL_LOOP = false;

void welcome_view_init_levels(Arena* arena, void* view_ptr);
void welcome_view_draw_levels(Arena* arena, const void* view_ptr);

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

void welcome_view_init(WelcomeView* view, Arena* arena, Size size, Position position) {
    const int gap_between_title_and_prompt = 1;

    // Sticky on top
    window_init(
      &view->win_title,
      arena,
      (Size){ .width = size.width, .height = WELCOME_TITLE_LINES + WINDOW_BORDER_WIDTH * 2 },
      (Position){ .x = position.x, .y = position.y },
      "",
      0,
      false);

    // Sticky under the title
    window_init(
      &view->win_instructions,
      arena,
      (Size){ .width = size.width, .height = INSTRUCTION_LINES + WINDOW_BORDER_WIDTH * 2 },
      (Position){ .x = position.x,
                  .y = view->win_title.outer_win.position.y +
                       view->win_title.outer_win.size.height + gap_between_title_and_prompt },
      "",
      0,
      false);

    // Sticky on below
    window_init(
      &view->win_copyright,
      arena,
      (Size){ .width = size.width, .height = 1 + WINDOW_BORDER_WIDTH * 2 },
      (Position){ .x = position.x, .y = position.y + size.height - 1 - WINDOW_BORDER_WIDTH * 2 },
      "",
      0,
      true);

    // Take remaining's space
    window_init(
      &view->win_levels,
      arena,
      (Size){ .width = size.width,
              .height = NB_LEVELS * (1 + WINDOW_BORDER_WIDTH * 2) + WINDOW_BORDER_WIDTH * 2 },
      (Position){
        .x = position.x,
        .y = position.y +
             ((view->win_copyright.outer_win.position.y - (view->win_title.outer_win.size.height)) -
              NB_LEVELS * (1 + WINDOW_BORDER_WIDTH * 2) + WINDOW_BORDER_WIDTH * 2) /
               2 +
             gap_between_title_and_prompt },
      "",
      NB_LEVELS,
      false);
    welcome_view_init_levels(arena, view);
}

void welcome_view_draw(Arena* arena, const void* view_ptr) {
    const WelcomeView* view = (const WelcomeView*)view_ptr;

    // Draw title window
    window_draw_border(&view->win_title, (BorderConfig){ .color = TERM_COLOR_TRANSPARENT });
    TextConfig title_text_config = (TextConfig){ .vertical_alignment = TEXT_VERTICAL_ABSOLUTE,
                                                 .horizontal_alignment = TEXT_HORIZONTAL_CENTER,
                                                 .absolute = { .x = 0, .y = 0 } };
    for (uint16_t i = 0; i < WELCOME_TITLE_LINES; i++) {
        title_text_config.absolute.y = i;
        text_draw(arena, &view->win_title, &title_text_config, "%s", WELCOME_TITLE[i]);
    }

    // Draw levels window
    window_draw_border(&view->win_levels, (BorderConfig){ .color = TERM_COLOR_WHITE });
    welcome_view_draw_levels(arena, view_ptr);

    // Draw instruction window
    window_draw_border(&view->win_instructions, (BorderConfig){ .color = TERM_COLOR_TRANSPARENT });
    TextConfig instruction_text_config =
      (TextConfig){ .vertical_alignment = TEXT_VERTICAL_ABSOLUTE,
                    .horizontal_alignment = TEXT_HORIZONTAL_CENTER,
                    .absolute = { .x = 0, .y = 0 } };
    for (uint16_t i = 0; i < INSTRUCTION_LINES; i++) {
        instruction_text_config.absolute.y = i;
        text_draw(arena, &view->win_instructions, &instruction_text_config, "%s", INSTRUCTION[i]);
    }

    // Draw copyright window
    window_draw_border(&view->win_copyright, (BorderConfig){ .color = TERM_COLOR_WHITE });
    TextConfig copyright_text_config = (TextConfig){ .vertical_alignment = TEXT_VERTICAL_CENTER,
                                                     .horizontal_alignment = TEXT_HORIZONTAL_CENTER,
                                                     .absolute = { .x = 0, .y = 0 } };
    text_draw(arena, &view->win_copyright, &copyright_text_config, "%s", COPYRIGHT);
}

void welcome_view_init_levels(Arena* arena, void* view_ptr) {
    WelcomeView* view = (WelcomeView*)view_ptr;

    unsigned short int max = 0;
    for (LEVEL level = 0; level < NB_LEVELS; level++) {
        max = MAX(max, strlen(level_to_string(level)));
    }

    for (LEVEL level = 0; level < NB_LEVELS; level++) {
        window_add_child(
          &view->win_levels,
          arena,
          (Size){ .width = max + LEVEL_SELECTED_FORMAT_LENGHT + WINDOW_BORDER_WIDTH * 2,
                  .height = 1 + WINDOW_BORDER_WIDTH * 2 },
          (Position){ .x = view->win_levels.content_win.size.width / 2 -
                           (max + LEVEL_SELECTED_FORMAT_LENGHT + WINDOW_BORDER_WIDTH * 2) / 2,
                      .y = level * (1 + WINDOW_BORDER_WIDTH * 2) },
          "",
          0,
          true);
    }
}

void welcome_view_draw_levels(Arena* arena, const void* view_ptr) {
    const WelcomeView* view = (const WelcomeView*)view_ptr;
    TextConfig prompt_text_config = (TextConfig){
        .vertical_alignment = TEXT_VERTICAL_ABSOLUTE,
        .horizontal_alignment = TEXT_HORIZONTAL_CENTER,
        .absolute = { .x = 0, .y = (view->win_levels.content_win.size.height / 2 - NB_LEVELS / 2) }
    };
    char level_string[view->win_levels.outer_win.size.width];
    bool has_border;
    for (int child = 0; child < NB_LEVELS; child++) {
        if (view->level == child) {
            has_border = false;
            snprintf(level_string,
                     view->win_levels.outer_win.size.width - LEVEL_SELECTED_FORMAT_LENGHT -
                       WINDOW_BORDER_WIDTH * 2,
                     LEVEL_SELECTED_FORMAT,
                     level_to_string(child));
        } else {
            has_border = true;
            snprintf(level_string,
                     view->win_levels.outer_win.size.width - 8,
                     "%s",
                     level_to_string(child));
        }
        wclear(view->win_levels.childs[child]->content_win.win);
        wclear(view->win_levels.childs[child]->outer_win.win);
        wrefresh(view->win_levels.childs[child]->content_win.win);
        wrefresh(view->win_levels.childs[child]->outer_win.win);
        window_draw_border(
          view->win_levels.childs[child],
          (BorderConfig){ .color = (has_border) ? TERM_COLOR_WHITE : TERM_COLOR_TRANSPARENT });
        text_draw(arena, view->win_levels.childs[child], &prompt_text_config, "%s", level_string);
        prompt_text_config.absolute.y++;
    }
}

void welcome_view_redraw(Arena* arena, const void* view_ptr) {
    welcome_view_draw_levels(arena, view_ptr);
    return;
}

void welcome_view_cleanup(void* view_ptr) {
    WelcomeView* view = (WelcomeView*)view_ptr;
    window_destroy(&view->win_title);
    window_destroy(&view->win_instructions);
    window_destroy(&view->win_levels);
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
