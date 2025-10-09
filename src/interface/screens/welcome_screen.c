#include "welcome_screen.h"

#include <assert.h>
#include <ncurses.h>

#include "../layout_utils.h"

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
static const int welcome_title_count = sizeof(welcome_title) / sizeof(welcome_title[0]);
static const int welcome_title_height = welcome_title_count;

void init_welcome_screen(WelcomeScreen* screen, int width, int height, int start_x, int start_y) {
    int welcome_title_width = strlen(welcome_title[0]);
    int x_padding = get_centered_offset(width, welcome_title_width);
    int y_padding = get_centered_offset(height, welcome_title_count);

    init_window(&screen->window, welcome_title_height + 4, welcome_title_width + 4, start_y + y_padding, start_x + x_padding, 2, "", 0, TERM_COLOR_WHITE);
}

void draw_welcome_screen(void* screen_ptr) {
    WelcomeScreen* screen = (WelcomeScreen*)screen_ptr;
    draw_window(&screen->window);
    for (int i = 0; i < welcome_title_count; i++) {
        mvwprintw(screen->window.content_win, i, 0, "%s", welcome_title[i]);
    }
    wrefresh(screen->window.content_win);
}

void cleanup_welcome_screen(void* screen_ptr) {
    WelcomeScreen* screen = (WelcomeScreen*)screen_ptr;
    destroy_window(&screen->window);
}

void handle_welcome_screen_input(void* screen_ptr, Action* action, int ch) {
    WelcomeScreen* screen = (WelcomeScreen*)screen_ptr;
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
