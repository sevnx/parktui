#include "game_screen.h"

#include "../text.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>

void init_game_screen_top_bar(GameScreenTopBar* top_bar,
                              const char* labels[],
                              const char* values[],
                              int section_count,
                              ParkTuiSize size,
                              ParkTuiPosition start_position);
void update_game_screen_top_bar(GameScreenTopBar* top_bar, const char* values[]);
void clear_game_screen_content(GameScreen* screen);
void draw_game_screen_top_bar(GameScreenTopBar* top_bar);
void update_game_screen_middle(GameScreen* screen);
void draw_game_screen_middle(GameScreen* screen);
void draw_game_screen_status_bar(GameScreen* screen);

void init_game_screen(GameScreen* screen,
                      const char* top_bar_values[],
                      ParkTuiSize size,
                      ParkTuiPosition start_position) {
    screen->count = 0;
    init_game_screen_top_bar(&screen->top_bar,
                             top_bar_values,
                             top_bar_values,
                             TOP_BAR_SECTION_COUNT,
                             size,
                             start_position);

    // Middle bar
    const int middle_height = size.height - TOP_BAR_HEIGHT - STATUS_BAR_HEIGHT;
    BorderConfig middle_border_config;
    init_border_config(&middle_border_config, 0, TERM_COLOR_WHITE);

    init_window(&screen->middle,
                (ParkTuiSize){ .width = size.width, .height = middle_height },
                (ParkTuiPosition){ .x = start_position.x, .y = start_position.y + TOP_BAR_HEIGHT },
                middle_border_config,
                "",
                0);

    // Bottom status bar
    BorderConfig bottom_border_config;
    init_border_config(&bottom_border_config, 1, TERM_COLOR_WHITE);
    init_window(&screen->status_bar,
                (ParkTuiSize){ .width = size.width, .height = STATUS_BAR_HEIGHT },
                (ParkTuiPosition){ .x = start_position.x,
                                   .y = start_position.y + TOP_BAR_HEIGHT + middle_height },
                bottom_border_config,
                "STATUS",
                0);
}

void cleanup_game_screen(void* screen_ptr) {
    GameScreen* screen = (GameScreen*)screen_ptr;
    for (int i = 0; i < screen->top_bar.section_count; i++) {
        destroy_window(&screen->top_bar.sections[i]);
        free(screen->top_bar.labels[i]);
        free(screen->top_bar.values[i]);
    }
    free(screen->top_bar.sections);
    screen->top_bar.sections = NULL;
    screen->top_bar.section_count = 0;
    destroy_window(&screen->middle);
    destroy_window(&screen->status_bar);
}

void initial_draw_game_screen(void* screen_ptr) {
    GameScreen* screen = (GameScreen*)screen_ptr;
    clear_game_screen_content(screen);
    draw_game_screen_top_bar(&screen->top_bar);
    draw_game_screen_middle(screen);
    draw_game_screen_status_bar(screen);
}

void refresh_draw_game_screen(void* screen_ptr) {
    GameScreen* screen = (GameScreen*)screen_ptr;
    update_game_screen_middle(screen);
}

void handle_game_screen_input(void* screen_ptr, Action* action, int ch) {
    GameScreen* screen = (GameScreen*)screen_ptr;
    switch (ch) {
        case '+':
            screen->count++;
            break;
        case '-':
            screen->count--;
            break;
        case 'q':
            action->tag = ACTION_QUIT;
            break;
        default:
            break;
    }
}

void init_game_screen_top_bar(GameScreenTopBar* top_bar,
                              const char* labels[],
                              const char* values[],
                              int section_count,
                              ParkTuiSize size,
                              ParkTuiPosition start_position) {
    top_bar->section_count = section_count;
    top_bar->labels = (char**)malloc(section_count * sizeof(char*));
    top_bar->values = (char**)malloc(section_count * sizeof(char*));

    for (int i = 0; i < section_count; i++) {
        top_bar->labels[i] = (char*)malloc((strlen(labels[i]) + 1) * sizeof(char));
        top_bar->values[i] = (char*)malloc((strlen(values[i]) + 1) * sizeof(char));
        strcpy(top_bar->labels[i], labels[i]);
        strcpy(top_bar->values[i], values[i]);
    }

    top_bar->sections = (ParkTuiWindow*)malloc(section_count * sizeof(ParkTuiWindow));

    int section_width = size.width / section_count;

    for (int i = 0; i < section_count; i++) {
        int x_pos = start_position.x + (i * section_width);
        BorderConfig border_config;
        init_border_config(&border_config, 1, TERM_COLOR_WHITE);
        init_window(&top_bar->sections[i],
                    (ParkTuiSize){ .width = section_width, .height = TOP_BAR_HEIGHT },
                    (ParkTuiPosition){ .x = x_pos, .y = start_position.y },
                    border_config,
                    top_bar->labels[i],
                    strlen(top_bar->labels[i]));
    }
}

void update_game_screen_top_bar(GameScreenTopBar* top_bar, const char* values[]) {
    for (int i = 0; i < top_bar->section_count; i++) {
        strcpy(top_bar->values[i], values[i]);
    }
}

void draw_game_screen_top_bar(GameScreenTopBar* top_bar) {
    for (int i = 0; i < top_bar->section_count; i++) {
        draw_window(&top_bar->sections[i]);
        int start_x = (top_bar->sections[i].size.width - 2 - strlen(top_bar->values[i])) / 2;

        TextConfig text_config = (TextConfig){ .vertical_position = TEXT_VERTICAL_CENTER,
                                               .alignment = TEXT_LINE_CENTERED,
                                               .absolute = { .x = -1, .y = -1 } };
        window_draw_text(&top_bar->sections[i], &text_config, "%s", top_bar->values[i]);
    }
}

void update_game_screen_middle(GameScreen* screen) {
    wclear(screen->middle.content_win);
    TextConfig text_config = (TextConfig){ .vertical_position = TEXT_VERTICAL_CENTER,
                                           .alignment = TEXT_LINE_CENTERED,
                                           .absolute = { .x = -1, .y = -1 } };
    window_draw_text(&screen->middle, &text_config, "%d", screen->count);
    wrefresh(screen->middle.content_win);
}

void draw_game_screen_middle(GameScreen* screen) {
    wclear(screen->middle.content_win);
    draw_window(&screen->middle);
    TextConfig text_config = (TextConfig){ .vertical_position = TEXT_VERTICAL_CENTER,
                                           .alignment = TEXT_LINE_CENTERED,
                                           .absolute = { .x = -1, .y = -1 } };
    window_draw_text(&screen->middle, &text_config, "%d", screen->count);
    wrefresh(screen->middle.content_win);
}

void draw_game_screen_status_bar(GameScreen* screen) {
    draw_window(&screen->status_bar);
    TextConfig text_config = (TextConfig){ .vertical_position = TEXT_VERTICAL_CENTER,
                                           .alignment = TEXT_LINE_CENTERED,
                                           .absolute = { .x = -1, .y = -1 } };
    window_draw_text(&screen->status_bar, &text_config, "Status");
    wrefresh(screen->status_bar.content_win);
}

void clear_game_screen_content(GameScreen* screen) {
    wclear(screen->middle.content_win);
    wrefresh(screen->middle.content_win);
}
