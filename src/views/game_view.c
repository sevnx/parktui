#include "game_view.h"

#include "../ui/text.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>

void game_view_top_bar_init(GameViewTopBar* top_bar,
                            const char* labels[],
                            const char* values[],
                            int section_count,
                            Size size,
                            Position start_position);

void game_view_top_bar_update(GameViewTopBar* top_bar, const char* values[]);
void game_view_clear_content(const GameView* view);
void game_view_draw_top_bar(const GameViewTopBar* top_bar);
void game_view_update_middle(const GameView* view);
void game_view_draw_middle(const GameView* view);
void game_view_draw_status_bar(const GameView* view);

void game_view_init(GameView* view,
                    const char* top_bar_values[],
                    Size size,
                    Position start_position) {
    view->count = 0;
    game_view_top_bar_init(
      &view->top_bar, top_bar_values, top_bar_values, TOP_BAR_SECTION_COUNT, size, start_position);

    // Middle bar
    const int middle_height = size.height - TOP_BAR_HEIGHT - STATUS_BAR_HEIGHT;
    BorderConfig middle_border_config;
    border_config_init(&middle_border_config, 0, TERM_COLOR_WHITE);

    window_init(&view->middle,
                (Size){ .width = size.width, .height = middle_height },
                (Position){ .x = start_position.x, .y = start_position.y + TOP_BAR_HEIGHT },
                middle_border_config,
                "");

    // Bottom status bar
    BorderConfig bottom_border_config;
    border_config_init(&bottom_border_config, 1, TERM_COLOR_WHITE);
    window_init(
      &view->status_bar,
      (Size){ .width = size.width, .height = STATUS_BAR_HEIGHT },
      (Position){ .x = start_position.x, .y = start_position.y + TOP_BAR_HEIGHT + middle_height },
      bottom_border_config,
      "STATUS");
}

void game_view_cleanup(void* view_ptr) {
    GameView* view = (GameView*)view_ptr;
    for (int i = 0; i < view->top_bar.section_count; i++) {
        window_destroy(&view->top_bar.sections[i]);
        free(view->top_bar.labels[i]);
        free(view->top_bar.values[i]);
    }
    free(view->top_bar.sections);
    free(view->top_bar.labels);
    free(view->top_bar.values);
    view->top_bar.sections = NULL;
    view->top_bar.section_count = 0;
    window_destroy(&view->middle);
    window_destroy(&view->status_bar);
}

void game_view_draw(const void* view_ptr) {
    const GameView* view = (GameView*)view_ptr;
    game_view_clear_content(view);
    game_view_draw_top_bar(&view->top_bar);
    game_view_draw_middle(view);
    game_view_draw_status_bar(view);
}

void game_view_redraw(const void* view_ptr) {
    const GameView* view = (GameView*)view_ptr;
    game_view_update_middle(view);
}

void game_view_handle_input(void* view_ptr, Action* action, bool* needs_redraw, int ch) {
    GameView* view = (GameView*)view_ptr;
    switch (ch) {
        case '+':
            view->count++;
            *needs_redraw = true;
            break;
        case '-':
            view->count--;
            *needs_redraw = true;
            break;
        case 'q':
            action->tag = ACTION_QUIT;
            break;
        default:
            break;
    }
}

void game_view_top_bar_init(GameViewTopBar* top_bar,
                            const char* labels[],
                            const char* values[],
                            int section_count,
                            Size size,
                            Position start_position) {
    top_bar->section_count = section_count;
    top_bar->labels = (char**)malloc(section_count * sizeof(char*));
    top_bar->values = (char**)malloc(section_count * sizeof(char*));

    for (int i = 0; i < section_count; i++) {
        top_bar->labels[i] = (char*)malloc((strlen(labels[i]) + 1));
        top_bar->values[i] = (char*)malloc((strlen(values[i]) + 1));
        strcpy(top_bar->labels[i], labels[i]);
        strcpy(top_bar->values[i], values[i]);
    }

    top_bar->sections = (ParkTuiWindow*)malloc(section_count * sizeof(ParkTuiWindow));

    int section_width = size.width / section_count;

    for (int i = 0; i < section_count; i++) {
        int x_pos = start_position.x + (i * section_width);
        BorderConfig border_config;
        border_config_init(&border_config, 1, TERM_COLOR_WHITE);
        window_init(&top_bar->sections[i],
                    (Size){ .width = section_width, .height = TOP_BAR_HEIGHT },
                    (Position){ .x = x_pos, .y = start_position.y },
                    border_config,
                    top_bar->labels[i]);
    }
}

void game_view_top_bar_update(GameViewTopBar* top_bar, const char* values[]) {
    for (int i = 0; i < top_bar->section_count; i++) {
        strcpy(top_bar->values[i], values[i]);
    }
}

void game_view_draw_top_bar(const GameViewTopBar* top_bar) {
    for (int i = 0; i < top_bar->section_count; i++) {
        window_draw(&top_bar->sections[i]);
        int start_x = (top_bar->sections[i].size.width - 2 - strlen(top_bar->values[i])) / 2;

        TextConfig text_config = (TextConfig){ .vertical_alignment = TEXT_VERTICAL_CENTER,
                                               .horizontal_alignment = TEXT_HORIZONTAL_CENTER,
                                               .absolute = { .x = 0, .y = 0 } };
        text_draw(&top_bar->sections[i], &text_config, "%s", top_bar->values[i]);
    }
}

void game_view_update_middle(const GameView* view) {
    wclear(view->middle.content_win);
    TextConfig text_config = (TextConfig){ .vertical_alignment = TEXT_VERTICAL_CENTER,
                                           .horizontal_alignment = TEXT_HORIZONTAL_CENTER,
                                           .absolute = { .x = 0, .y = 0 } };
    text_draw(&view->middle, &text_config, "%d", view->count);
    wrefresh(view->middle.content_win);
}

void game_view_draw_middle(const GameView* view) {
    wclear(view->middle.content_win);
    window_draw(&view->middle);
    TextConfig text_config = (TextConfig){ .vertical_alignment = TEXT_VERTICAL_CENTER,
                                           .horizontal_alignment = TEXT_HORIZONTAL_CENTER,
                                           .absolute = { .x = 0, .y = 0 } };
    text_draw(&view->middle, &text_config, "%d", view->count);
    wrefresh(view->middle.content_win);
}

void game_view_draw_status_bar(const GameView* view) {
    window_draw(&view->status_bar);
    TextConfig text_config = (TextConfig){ .vertical_alignment = TEXT_VERTICAL_CENTER,
                                           .horizontal_alignment = TEXT_HORIZONTAL_CENTER,
                                           .absolute = { .x = 0, .y = 0 } };
    text_draw(&view->status_bar, &text_config, "Status");
    wrefresh(view->status_bar.content_win);
}

void game_view_clear_content(const GameView* view) {
    wclear(view->middle.content_win);
    wrefresh(view->middle.content_win);
}
