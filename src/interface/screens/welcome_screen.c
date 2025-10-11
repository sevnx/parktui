#include "welcome_screen.h"

#include <assert.h>
#include <ncurses.h>

#include "../text.h"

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

void init_welcome_screen(WelcomeScreen* screen, ParkTuiSize size, ParkTuiPosition position) {
    BorderConfig border_config;
    init_border_config(&border_config, 1, TERM_COLOR_WHITE);

    const int gap_between_title_and_prompt = 1;
    int title_y =
      position.y + (size.height / 4) - ((welcome_title_height + border_config.width * 2) / 2);
    init_window(&screen->title_window,
                (ParkTuiSize){ .width = size.width,
                               .height = welcome_title_height + border_config.width * 2 },
                (ParkTuiPosition){ .x = position.x, .y = title_y },
                border_config,
                "");

    init_window(&screen->prompt_window,
                (ParkTuiSize){ .width = size.width, .height = 1 + border_config.width * 2 },
                (ParkTuiPosition){ .x = position.x,
                                   .y = title_y + screen->title_window.size.height +
                                        gap_between_title_and_prompt },
                border_config,
                "");

    init_window(
      &screen->copyright_window,
      (ParkTuiSize){ .width = size.width, .height = 1 + border_config.width * 2 },
      (ParkTuiPosition){ .x = position.x, .y = size.height - 1 - border_config.width * 2 },
      border_config,
      "");
}

void initial_draw_welcome_screen(void* screen_ptr) {
    WelcomeScreen* screen = (WelcomeScreen*)screen_ptr;

    // Draw title window
    draw_window(&screen->title_window);
    TextConfig title_text_config = (TextConfig){ .vertical_position = TEXT_VERTICAL_ABSOLUTE,
                                                 .alignment = TEXT_LINE_CENTERED,
                                                 .absolute = { .x = -1, .y = -1 } };
    for (int i = 0; i < welcome_title_count; i++) {
        title_text_config.absolute.y = i;
        window_draw_text(&screen->title_window, &title_text_config, "%s", welcome_title[i]);
    }
    wrefresh(screen->title_window.content_win);

    // Draw prompt window
    draw_window(&screen->prompt_window);
    TextConfig prompt_text_config = (TextConfig){ .vertical_position = TEXT_VERTICAL_CENTER,
                                                  .alignment = TEXT_LINE_CENTERED,
                                                  .absolute = { .x = -1, .y = -1 } };
    window_draw_text(&screen->prompt_window, &prompt_text_config, "%s", prompt);
    wrefresh(screen->prompt_window.content_win);

    // Draw copyright window
    draw_window(&screen->copyright_window);
    TextConfig copyright_text_config = (TextConfig){ .vertical_position = TEXT_VERTICAL_CENTER,
                                                     .alignment = TEXT_LINE_CENTERED,
                                                     .absolute = { .x = -1, .y = -1 } };
    window_draw_text(&screen->copyright_window, &copyright_text_config, "%s", copyright);
}

void refresh_draw_welcome_screen(void* screen_ptr) {
    (void)screen_ptr;
    return;
}

void cleanup_welcome_screen(void* screen_ptr) {
    WelcomeScreen* screen = (WelcomeScreen*)screen_ptr;
    destroy_window(&screen->title_window);
    destroy_window(&screen->prompt_window);
    destroy_window(&screen->copyright_window);
}

void handle_welcome_screen_input(void* screen_ptr, Action* action, int ch) {
    (void)screen_ptr;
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
