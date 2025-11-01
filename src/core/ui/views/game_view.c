#include "game_view.h"

#include "core/ui/view.h"
#include "lib/ui/layout_utils.h"
#include "lib/ui/text.h"
#include <assert.h>
#include <stdint.h>

#define TOP_BAR_SECTION_COUNT 4
#define TOP_BAR_HEIGHT 3
#define STATUS_BAR_HEIGHT 3

typedef enum {
    HUD_WINDOW_BALANCE = 0,
    HUD_WINDOW_PLACES,
    HUD_WINDOW_SATISFACTION,
    HUD_WINDOW_TIME,
} HUDWindowKind;

static const char* get_hud_window_label(HUDWindowKind kind) {
    switch (kind) {
        case HUD_WINDOW_BALANCE:
            return "Balance";
        case HUD_WINDOW_PLACES:
            return "Places";
        case HUD_WINDOW_SATISFACTION:
            return "Satisfaction";
        case HUD_WINDOW_TIME:
            return "Time";
        default:
            assert(false);
    }
    return NULL;
}

char* get_hud_window_value(Arena* arena,
                           HUDWindowKind kind,
                           const HUDData* hud_data,
                           size_t max_length);

// Draw functions (Static elements)
void game_view_draw_hud_windows(const GameView* view);
void game_view_draw_map(Arena* frame, const GameView* view);
void game_view_draw_status_bar(Arena* frame, const GameView* view);

// Update functions (Dynamic elements)
void game_view_update_content(Arena* frame, const GameView* view);
void game_view_update_hud_content(Arena* frame, const GameView* view);

void game_view_init_data(GameView* view, HUDData* hud_data, Map* map,) {
    view->hud_data = hud_data;
    view->map = map;
}

void game_view_init_windows(void* view_ptr, Arena* arena, Size size) {
    GameView* view = (GameView*)view_ptr;

    Position position = get_centered_position(size, SCREEN_SIZE);

    window_init(&view->hud, arena, SCREEN_SIZE, position, "", TOP_BAR_SECTION_COUNT, false);
    for (uint16_t i = 0; i < TOP_BAR_SECTION_COUNT; i++) {
        // Last section takes remaining width avilable
        uint16_t section_width =
          (i == TOP_BAR_SECTION_COUNT - 1)
            ? view->hud.content_win.size.width -
                i * (view->hud.content_win.size.width / TOP_BAR_SECTION_COUNT)
            : view->hud.content_win.size.width / TOP_BAR_SECTION_COUNT;
        window_add_child(
          &view->hud,
          arena,
          (Size){ .width = section_width, .height = TOP_BAR_HEIGHT },
          (Position){ .x = i * (view->hud.content_win.size.width / TOP_BAR_SECTION_COUNT), .y = 0 },
          get_hud_window_label(i),
          0,
          true);
    }

    // Middle bar
    const uint16_t middle_height = SCREEN_SIZE.height - TOP_BAR_HEIGHT - STATUS_BAR_HEIGHT;
    window_init(&view->middle,
                arena,
                (Size){ .width = SCREEN_SIZE.width, .height = middle_height },
                (Position){ .x = position.x, .y = position.y + TOP_BAR_HEIGHT },
                "",
                0,
                false);

    // Bottom status bar
    window_init(&view->status_bar,
                arena,
                (Size){ .width = SCREEN_SIZE.width, .height = STATUS_BAR_HEIGHT },
                (Position){ .x = position.x, .y = position.y + TOP_BAR_HEIGHT + middle_height },
                "STATUS",
                0,
                true);
}

void game_view_cleanup_windows(void* view_ptr) {
    GameView* view = (GameView*)view_ptr;
    window_destroy(&view->hud);
    window_destroy(&view->middle);
    window_destroy(&view->status_bar);
}

void game_view_draw(void* view_ptr, Arena* frame) {
    const GameView* view = (const GameView*)view_ptr;

    game_view_draw_hud_windows(view);
    game_view_draw_map(frame, view);
    game_view_draw_status_bar(frame, view);
}

void game_view_refresh(void* view_ptr, Arena* frame) {
    const GameView* view = (const GameView*)view_ptr;

    game_view_update_hud_content(frame, view);
    game_view_update_content(frame, view);
}

void game_view_handle_input(void* view_ptr, Action* action, bool* needs_redraw, int ch) {
    GameView* view = (GameView*)view_ptr;
    switch (ch) {
        case 'q':
            action->tag = ACTION_QUIT;
            break;
        default:
            break;
    }
}

void game_view_draw_hud_windows(const GameView* view) {
    for (int i = 0; i < TOP_BAR_SECTION_COUNT; i++) {
        window_draw_border(view->hud.childs[i], (BorderConfig){ .color = TERM_COLOR_WHITE });
    }
}

void game_view_draw_map(Arena* frame, const GameView* view) {
    for (uint16_t x = 0; x < view->map->size.height; x++) {
        for (uint16_t y = 0; y < view->map->size.width; y++) {
            Cell* cell = &view->map->cell[x][y];
            chtype ch = ' ';
            uint8_t color = TERM_COLOR_WHITE;

            switch (cell->type) {
                case WALL:
                    ch = ACS_BLOCK;
                    break;

                case ROAD: {
                    if (cell->data.road.directionCount == 1) {
                        switch (cell->data.road.directions[0]) {
                            case UP: {
                                ch = ACS_UARROW;
                                break;
                            }
                            case DOWN:  {
                            ch = ACS_DARROW;
                            break;
                            }
                            case LEFT:  {
                            ch = ACS_LARROW;
                            break;
                            }
                            case RIGHT: {
                            ch = ACS_RARROW;
                            break;
                            }
                        }
                    } else {
                        ch = L'.';
                    }
                    break;
                }

                case PARKING_SLOT:
                    ch = L'/';
                    break;

                case PARKING_SLOT_INDICATOR:
                    ch = ACS_BLOCK;
                    if (cell->data.indicator.indicator->slot->occupied)
                        color = TERM_COLOR_RED;
                    else
                        color = TERM_COLOR_GREEN;
                    break;

                case ENTRY:
                case EXIT:
                    ch = ' ';
                    break;

                case BARRIER:
                    ch = ACS_VLINE;
                    color = TERM_COLOR_YELLOW;
                    break;

                case TICKETMACHINE:
                    ch = ACS_BTEE;
                    color = TERM_COLOR_CYAN;
                    break;
            }

            wattron(view->middle.content_win.win, COLOR_PAIR(color));
            mvwaddch(view->middle.content_win.win, x, y, ch);
            wattroff(view->middle.content_win.win, COLOR_PAIR(color));
        }
    }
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

void game_view_update_hud_content(Arena* frame, const GameView* view) {
    for (int i = 0; i < TOP_BAR_SECTION_COUNT; i++) {
        const ParkTuiWindow* window = view->hud.childs[i];
        wclear(window->content_win.win);
        TextConfig text_config = (TextConfig){ .vertical_alignment = TEXT_VERTICAL_CENTER,
                                               .horizontal_alignment = TEXT_HORIZONTAL_CENTER,
                                               .absolute = { .x = 0, .y = 0 } };
        char* value = get_hud_window_value(
          frame, (HUDWindowKind)i, view->hud_data, window->content_win.size.width);
        text_draw(frame, window, &text_config, "%s", value);
        wrefresh(window->content_win.win);
    }
}

void game_view_update_content(Arena* frame, const GameView* view) {
    wclear(view->middle.content_win.win);
    TextConfig text_config = (TextConfig){ .vertical_alignment = TEXT_VERTICAL_CENTER,
                                           .horizontal_alignment = TEXT_HORIZONTAL_CENTER,
                                           .absolute = { .x = 0, .y = 0 } };
    text_draw(frame, &view->middle, &text_config, "%d", *view->count);
    wrefresh(view->middle.content_win.win);
}

char* get_hud_window_value(Arena* arena,
                           HUDWindowKind kind,
                           const HUDData* hud_data,
                           size_t max_length) {
    char* value = arena_alloc(arena, max_length);
    switch (kind) {
        case HUD_WINDOW_BALANCE:;
            snprintf(value, max_length, "$%.2f", *hud_data->balance);
            break;
        case HUD_WINDOW_PLACES:;
            snprintf(
              value, max_length, "%d / %d", *hud_data->occupied_places, *hud_data->total_places);
            break;
        case HUD_WINDOW_SATISFACTION:;
            snprintf(value, max_length, "%.0f%%", *hud_data->satisfaction * 100);
            break;
        case HUD_WINDOW_TIME:
            snprintf(value, max_length, "Time : %d s", *hud_data->time);
            break;
    }
    return value;
}
