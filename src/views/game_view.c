#include "game_view.h"

#include "../ui/text.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>

void game_view_top_bar_init(Arena* arena,
                            GameViewTopBar* top_bar,
                            const char* labels[],
                            const char* values[],
                            int section_count,
                            Size size,
                            Position position);
void game_view_clear_content(const GameView* view);
void game_view_draw_top_bar(Arena* frame, const GameViewTopBar* top_bar);
void game_view_draw_middle(Arena* frame, const GameView* view);
void game_view_draw_status_bar(Arena* frame, const GameView* view);
void game_view_draw_count(Arena* frame, const GameView* view);

void game_view_init(Arena* arena,
                    GameView* view,
                    const char* top_bar_values[],
                    int* count,
                    Size size,
                    Position start_position) {
    view->count = count;
    game_view_top_bar_init(arena,
                           &view->top_bar,
                           top_bar_values,
                           top_bar_values,
                           TOP_BAR_SECTION_COUNT,
                           size,
                           start_position);

    // Middle bar
    const int middle_height = size.height - TOP_BAR_HEIGHT - STATUS_BAR_HEIGHT;

    window_init(&view->middle,
                arena,
                (Size){ .width = size.width, .height = middle_height },
                (Position){ .x = start_position.x, .y = start_position.y + TOP_BAR_HEIGHT },
                "",
                0,
                false);

    // Bottom status bar
    window_init(
      &view->status_bar,
      arena,
      (Size){ .width = size.width, .height = STATUS_BAR_HEIGHT },
      (Position){ .x = start_position.x, .y = start_position.y + TOP_BAR_HEIGHT + middle_height },
      "STATUS",
      0,
      true);
}

void game_view_cleanup(void* view_ptr) {
    GameView* view = (GameView*)view_ptr;
    for (int i = 0; i < view->top_bar.section_count; i++) {
        window_destroy(&view->top_bar.sections[i]);
    }
    window_destroy(&view->middle);
    window_destroy(&view->status_bar);
}

void game_view_draw(Arena* frame, const void* view_ptr) {
    const GameView* view = (GameView*)view_ptr;
    game_view_clear_content(view);
    game_view_draw_top_bar(frame, &view->top_bar);
    game_view_draw_middle(frame, view);
    game_view_draw_status_bar(frame, view);
}

void game_view_redraw(Arena* frame, const void* view_ptr) {
    const GameView* view = (GameView*)view_ptr;
    game_view_draw_middle(frame, view);
}

void game_view_handle_input(void* view_ptr, Action* action, bool* needs_redraw, int ch) {
    GameView* view = (GameView*)view_ptr;
    switch (ch) {
        case '+':
            (*view->count)++;
            *needs_redraw = true;
            break;
        case '-':
            (*view->count)--;
            *needs_redraw = true;
            break;
        case 'q':
            action->tag = ACTION_QUIT;
            break;
        default:
            break;
    }
}

void game_view_top_bar_init(Arena* arena,
                            GameViewTopBar* top_bar,
                            const char* labels[],
                            const char* values[],
                            int section_count,
                            Size size,
                            Position start_position) {
    top_bar->section_count = section_count;
    top_bar->labels = (char**)arena_alloc(arena, section_count * sizeof(char*));
    top_bar->values = (char**)arena_alloc(arena, section_count * sizeof(char*));

    for (int i = 0; i < section_count; i++) {
        top_bar->labels[i] = (char*)arena_alloc(arena, (strlen(labels[i]) + 1));
        if (top_bar->labels[i] == NULL) {
            fprintf(stderr, "Failed to allocate label\n");
            exit(EXIT_FAILURE);
        }
        top_bar->values[i] = (char*)arena_alloc(arena, (strlen(values[i]) + 1));
        if (top_bar->values[i] == NULL) {
            fprintf(stderr, "Failed to allocate value\n");
            exit(EXIT_FAILURE);
        }
        strcpy(top_bar->labels[i], labels[i]);
        strcpy(top_bar->values[i], values[i]);
    }

    top_bar->sections = (ParkTuiWindow*)arena_alloc(arena, section_count * sizeof(ParkTuiWindow));

    int section_width = size.width / section_count;

    for (int i = 0; i < section_count; i++) {
        int x_pos = start_position.x + (i * section_width);
        window_init(&top_bar->sections[i],
                    arena,
                    (Size){ .width = section_width, .height = TOP_BAR_HEIGHT },
                    (Position){ .x = x_pos, .y = start_position.y },
                    top_bar->labels[i],
                    0,
                    true);
    }
}

void game_view_draw_top_bar(Arena* frame, const GameViewTopBar* top_bar) {
    for (int i = 0; i < top_bar->section_count; i++) {
        window_draw_border(&top_bar->sections[i], (BorderConfig){ .color = TERM_COLOR_WHITE });
        int start_x =
          (top_bar->sections[i].outer_win.size.width - 2 - strlen(top_bar->values[i])) / 2;

        TextConfig text_config = (TextConfig){ .vertical_alignment = TEXT_VERTICAL_CENTER,
                                               .horizontal_alignment = TEXT_HORIZONTAL_CENTER,
                                               .absolute = { .x = 0, .y = 0 } };
        text_draw(frame, &top_bar->sections[i], &text_config, "%s", top_bar->values[i]);
    }
}

void game_view_update_middle(Arena* frame, const GameView* view) {
    wclear(view->middle.content_win.win);
    TextConfig text_config = (TextConfig){ .vertical_alignment = TEXT_VERTICAL_CENTER,
                                           .horizontal_alignment = TEXT_HORIZONTAL_CENTER,
                                           .absolute = { .x = 0, .y = 0 } };
    text_draw(frame, &view->middle, &text_config, "%d", view->count);
    wrefresh(view->middle.content_win.win);
}

void game_view_draw_middle(Arena* frame, const GameView* view) {
    wclear(view->middle.content_win.win);
    window_draw_border(&view->middle, (BorderConfig){ .color = TERM_COLOR_TRANSPARENT });
    TextConfig text_config = (TextConfig){ .vertical_alignment = TEXT_VERTICAL_CENTER,
                                           .horizontal_alignment = TEXT_HORIZONTAL_CENTER,
                                           .absolute = { .x = 0, .y = 0 } };
    text_draw(frame, &view->middle, &text_config, "%d", *view->count);
    wrefresh(view->middle.content_win.win);
}

void game_view_draw_status_bar(Arena* frame, const GameView* view) {
    window_draw_border(&view->status_bar, (BorderConfig){ .color = TERM_COLOR_WHITE });
    TextConfig text_config = (TextConfig){ .vertical_alignment = TEXT_VERTICAL_CENTER,
                                           .horizontal_alignment = TEXT_HORIZONTAL_CENTER,
                                           .absolute = { .x = 0, .y = 0 } };
    text_draw(frame, &view->status_bar, &text_config, "Status");
    wrefresh(view->status_bar.content_win.win);
}

void game_view_clear_content(const GameView* view) {
    wclear(view->middle.content_win.win);
    wrefresh(view->middle.content_win.win);
}
