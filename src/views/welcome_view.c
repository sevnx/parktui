#include "welcome_view.h"

#include <assert.h>
#include <ncurses.h>

#include "../ui/text.h"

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
static const char* copyright =
  "\u00A9 Seweryn CZYKINOWSKI | Florian COLLIN | Lilian DUCHANOIS - 2025";
static const char* prompt = "Press ENTER to start";
static const int welcome_title_count = sizeof(welcome_title) / sizeof(welcome_title[0]);
static const int welcome_title_height = welcome_title_count;

void welcome_view_init(WelcomeView* screen, ParkTuiSize size, ParkTuiPosition position) {
    BorderConfig border_config;
    border_config_init(&border_config, 1, TERM_COLOR_WHITE);

    const int gap_between_title_and_prompt = 1;
    int title_y =
      position.y + (size.height / 4) - ((welcome_title_height + border_config.width * 2) / 2);
    window_init(&screen->title_window,
                (ParkTuiSize){ .width = size.width,
                               .height = welcome_title_height + border_config.width * 2 },
                (ParkTuiPosition){ .x = position.x, .y = title_y },
                border_config,
                "");

    window_init(&screen->prompt_window,
                (ParkTuiSize){ .width = size.width, .height = 1 + border_config.width * 2 },
                (ParkTuiPosition){ .x = position.x,
                                   .y = title_y + screen->title_window.size.height +
                                        gap_between_title_and_prompt },
                border_config,
                "");

    window_init(
      &screen->copyright_window,
      (ParkTuiSize){ .width = size.width, .height = 1 + border_config.width * 2 },
      (ParkTuiPosition){ .x = position.x, .y = size.height - 1 - border_config.width * 2 },
      border_config,
      "");
}

void welcome_view_draw(void* view_ptr) {
    WelcomeView* view = (WelcomeView*)view_ptr;

    // Draw title window
    window_draw(&view->title_window);
    TextConfig title_text_config = (TextConfig){ .vertical_position = TEXT_VERTICAL_ABSOLUTE,
                                                 .alignment = TEXT_LINE_CENTERED,
                                                 .absolute = { .x = 0, .y = 0 } };
    for (int i = 0; i < welcome_title_count; i++) {
        title_text_config.absolute.y = i;
        text_draw(&view->title_window, &title_text_config, "%s", welcome_title[i]);
    }
    wrefresh(view->title_window.content_win);

    // Draw prompt window
    window_draw(&view->prompt_window);
    TextConfig prompt_text_config = (TextConfig){ .vertical_position = TEXT_VERTICAL_CENTER,
                                                  .alignment = TEXT_LINE_CENTERED,
                                                  .absolute = { .x = 0, .y = 0 } };
    text_draw(&view->prompt_window, &prompt_text_config, "%s", prompt);
    wrefresh(view->prompt_window.content_win);

    // Draw copyright window
    window_draw(&view->copyright_window);
    TextConfig copyright_text_config = (TextConfig){ .vertical_position = TEXT_VERTICAL_CENTER,
                                                     .alignment = TEXT_LINE_CENTERED,
                                                     .absolute = { .x = 0, .y = 0 } };
    text_draw(&view->copyright_window, &copyright_text_config, "%s", copyright);
}

void welcome_view_redraw(void* view_ptr) {
    (void)view_ptr;
    return;
}

void welcome_view_cleanup(void* view_ptr) {
    WelcomeView* view = (WelcomeView*)view_ptr;
    window_destroy(&view->title_window);
    window_destroy(&view->prompt_window);
    window_destroy(&view->copyright_window);
}

void welcome_view_handle_input(void* view_ptr, Action* action, bool* needs_redraw, int ch) {
    (void)view_ptr;
    switch (ch) {
        case '\n':
            action->tag = ACTION_CHANGE_SCREEN;
            action->data.change_screen.screen = SCREEN_GAME;
            break;
        case 'q':
            action->tag = ACTION_QUIT;
            break;
        default:
            break;
    }
}
