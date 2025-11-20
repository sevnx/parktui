#include "session.h"

#include "core/map/direction.h"
#include "core/map/map.h"
#include "core/ui/view.h"
#include "lib/error/unwrap.h"
#include "lib/ui/layout_utils.h"
#include "lib/ui/terminal.h"
#include "lib/ui/text.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <wchar.h>

#define TOP_BAR_SECTION_COUNT 4
#define TOP_BAR_HEIGHT 3
#define STATUS_BAR_HEIGHT 3

typedef enum {
    HUD_WINDOW_BALANCE = 0,
    HUD_WINDOW_PLACES,
    HUD_WINDOW_SATISFACTION,
    HUD_WINDOW_TIME,
} HUDWindowKind;

static const wchar_t* get_hud_window_label(HUDWindowKind kind) {
    switch (kind) {
        case HUD_WINDOW_BALANCE:
            return L"Balance";
        case HUD_WINDOW_PLACES:
            return L"Places";
        case HUD_WINDOW_SATISFACTION:
            return L"Satisfaction";
        case HUD_WINDOW_TIME:
            return L"Time";
        default:
            assert(false);
    }
    return NULL;
}

wchar_t* get_hud_window_value(Arena* arena,
                              HUDWindowKind kind,
                              const HUDData* hud_data,
                              size_t max_length);

// Draw functions (Static elements)
void game_view_draw_hud_windows(const SessionView* view);
void game_view_draw_map(SessionView* view);
void game_view_draw_status_bar(Arena* frame, const SessionView* view);

// Update functions (Dynamic elements)
void game_view_update_hud_content(Arena* frame, const SessionView* view);
void game_view_refresh_vehicles(SessionView* view);
void game_view_refresh_occupancy(SessionView* view);
void game_view_refresh_status_bar(Arena* frame, const SessionView* view);

void session_view_init_data(SessionView* view,
                            VehicleManager* vehicle_manager,
                            HUDData* hud_data,
                            Map* map) {
    view->vehicle_manager = vehicle_manager;
    view->hud_data = hud_data;
    view->map = map;
    view->mode = SESSION_VIEW_MODE_VEHICLES;
}

void session_view_init_windows(void* view_ptr, Arena* arena, Size size) {
    SessionView* view = (SessionView*)view_ptr;

    Position position = get_centered_position(size, SCREEN_SIZE);

    window_init(&view->hud, arena, SCREEN_SIZE, position, L"", TOP_BAR_SECTION_COUNT, false);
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
                L"",
                0,
                false);

    // Bottom status bar
    window_init(&view->status_bar,
                arena,
                (Size){ .width = SCREEN_SIZE.width, .height = STATUS_BAR_HEIGHT },
                (Position){ .x = position.x, .y = position.y + TOP_BAR_HEIGHT + middle_height },
                L"STATUS",
                0,
                true);
}

void session_view_cleanup_windows(void* view_ptr) {
    SessionView* view = (SessionView*)view_ptr;
    window_destroy(&view->hud);
    window_destroy(&view->middle);
    window_destroy(&view->status_bar);
}

void session_view_draw(void* view_ptr, Arena* frame) {
    SessionView* view = (SessionView*)view_ptr;

    game_view_draw_hud_windows(view);
    game_view_draw_status_bar(frame, view);
}

void session_view_refresh(void* view_ptr, Arena* frame) {
    SessionView* view = (SessionView*)view_ptr;

    game_view_update_hud_content(frame, view);
    game_view_draw_map(view);
    game_view_refresh_status_bar(frame, view);
    switch (view->mode) {
        case SESSION_VIEW_MODE_OCCUPANCY:
            game_view_refresh_occupancy(view);
            break;
        case SESSION_VIEW_MODE_VEHICLES:
            game_view_refresh_vehicles(view);
            break;
    }
}

void session_view_handle_input(void* view_ptr, Action* action, bool* needs_redraw, int ch) {
    SessionView* view = (SessionView*)view_ptr;
    (void)action;

    switch (ch) {
        case 'v':
        case 'V':
            view->mode = NEXT_VIEW_MODE(view->mode);
            *needs_redraw = true;
            break;
        default:
            break;
    }
}

void game_view_draw_hud_windows(const SessionView* view) {
    for (int i = 0; i < TOP_BAR_SECTION_COUNT; i++) {
        window_draw_border(view->hud.childs[i], (BorderConfig){ .color = TERM_COLOR_WHITE });
    }
}

void game_view_draw_map(SessionView* view) {
    for (uint16_t x = 0; x < view->map->size.height; x++) {
        for (uint16_t y = 0; y < view->map->size.width; y++) {
            Cell* cell = &view->map->cells[x][y];
            wchar_t ch = L' ';
            TermColor color = TERM_COLOR_WHITE;

            switch (cell->type) {
                case WALL:
                    ch = L'█';
                    break;

                case ROAD:
                    if (view->mode == SESSION_VIEW_MODE_OCCUPANCY && cell->data.road.occupied) {
                        ch = L'█';
                        color = TERM_COLOR_RED;
                        break;
                    }
                    switch (cell->data.road.direction) {
                        case NORTH:
                            ch = L'⇧';
                            break;
                        case SOUTH:
                            ch = L'⇩';
                            break;
                        case WEST:
                            ch = L'⇦';
                            break;
                        case EAST:
                            ch = L'⇨';
                            break;
                        case NORTH_EAST:
                        case NORTH_WEST:
                        case SOUTH_EAST:
                        case SOUTH_WEST:
                            ch = L'🯀';
                            break;
                        default:
                            assert(false);
                            break;
                    }
                    break;

                case PARKING_SLOT:
                    switch (view->mode) {
                        case SESSION_VIEW_MODE_VEHICLES:
                            ch = L'⁞';
                            break;
                        case SESSION_VIEW_MODE_OCCUPANCY:
                            color = TERM_COLOR_RED;
                            if (cell->data.parking_slot.parking_slot->slot.occupied) {
                                ch = L'█';
                            } else {
                                ch = L' ';
                            }
                            break;
                        default:
                            assert(false);
                            break;
                    }
                    break;

                case PARKING_SLOT_INDICATOR:
                    ch = L'░';
                    if (cell->data.indicator.indicator->slot.occupied) {
                        color = TERM_COLOR_RED;
                    } else {
                        color = TERM_COLOR_GREEN;
                    }
                    break;

                case ENTRY:
                    ch = L'⁙';
                    switch (view->mode) {
                        case SESSION_VIEW_MODE_OCCUPANCY:
                            if (cell->data.entry.entry->slot.occupied) {
                                ch = L'█';
                                color = TERM_COLOR_RED;
                            }
                            break;
                        case SESSION_VIEW_MODE_VEHICLES:
                            ch = L'⁙';
                            break;
                        default:
                            assert(false);
                    }

                case EXIT:
                    ch = L'⁙';
                    switch (view->mode) {
                        case SESSION_VIEW_MODE_OCCUPANCY:
                            if (cell->data.exit.exit->slot.occupied) {
                                ch = L'█';
                                color = TERM_COLOR_RED;
                            }
                            break;
                        case SESSION_VIEW_MODE_VEHICLES:
                            ch = L'⁙';
                            break;
                        default:
                            assert(false);
                    }
                    break;

                case BARRIER:
                    ch = L'╽';
                    color = TERM_COLOR_YELLOW;
                    break;

                case TICKET_MACHINE:
                    ch = L'◙';
                    color = TERM_COLOR_CYAN;
                    break;
            }

            UNWRAP_RESULT(wattron(view->middle.content_win.win, COLOR_PAIR(color)));
            UNWRAP_RESULT(mvwaddnwstr(view->middle.content_win.win, x, y, &ch, 1));
            UNWRAP_RESULT(wattroff(view->middle.content_win.win, COLOR_PAIR(color)));
        }
    }
    UNWRAP_RESULT(wnoutrefresh(view->middle.content_win.win));
}

void game_view_draw_status_bar(Arena* frame, const SessionView* view) {
    (void)frame;
    window_draw_border(&view->status_bar, (BorderConfig){ .color = TERM_COLOR_WHITE });
}

void game_view_refresh_status_bar(Arena* frame, const SessionView* view) {
    werase(view->status_bar.content_win.win);
    (void)frame;
    TextConfig text_config = (TextConfig){ .vertical_alignment = TEXT_VERTICAL_CENTER,
                                           .horizontal_alignment = TEXT_HORIZONTAL_CENTER,
                                           .absolute = { .x = 0, .y = 0 } };
    if (view->vehicle_manager->manual_vehicle_control) {
        text_draw(frame,
                  &view->status_bar,
                  &text_config,
                  L"'s' - TOGGLE OFF MANUAL | 'n' - NEXT VEHICLE | 'c' - SPAWN VEHICLE | '↑ / ← / "
                  L"→' - MOVE VEHICLE");
    } else {
        text_draw(
          frame, &view->status_bar, &text_config, L"'s' - TOGGLE ON MANUAL | 'c' - SPAWN VEHICLE");
    }
}

void game_view_update_hud_content(Arena* frame, const SessionView* view) {
    for (int i = 0; i < TOP_BAR_SECTION_COUNT; i++) {
        const ParkTuiWindow* window = view->hud.childs[i];
        UNWRAP_RESULT(werase(window->content_win.win));
        TextConfig text_config = (TextConfig){ .vertical_alignment = TEXT_VERTICAL_CENTER,
                                               .horizontal_alignment = TEXT_HORIZONTAL_CENTER,
                                               .absolute = { .x = 0, .y = 0 } };
        wchar_t* value = get_hud_window_value(
          frame, (HUDWindowKind)i, view->hud_data, window->content_win.size.width);
        text_draw(frame, window, &text_config, L"%ls", value);
    }
}

void game_view_draw_vehicle(ParkTuiInnerWindow* window, Vehicle* vehicle, TermColor color) {
    WINDOW* win = window->win;
    Size size = vehicle_get_size(vehicle);
    wchar_t** repr = vehicle->model->representations[vehicle->facing];
    PositionLine front = vehicle->front;

    if (color == TERM_COLOR_TRANSPARENT) {
        color = (TermColor)vehicle->color;
    }
    UNWRAP_RESULT(wattron(win, COLOR_PAIR(color)));

    switch (vehicle->facing) {
        case CARDINAL_DIRECTION_NORTH:
            // Front is top edge (horizontal line), vehicle extends downward (+x)
            // Find the leftmost point (min y) on the front line
            {
                uint16_t front_x = front.start.x;
                uint16_t front_y_min = front.start.y < front.end.y ? front.start.y : front.end.y;
                for (int row = 0; row < size.height; row++) {
                    for (int col = 0; col < size.width; col++) {
                        wchar_t ch = repr[row][col];
                        int screen_x = front_x + row;
                        int screen_y = front_y_min + col;
                        mvwaddnwstr(win, screen_x, screen_y, &ch, 1);
                    }
                }
            }
            break;

        case CARDINAL_DIRECTION_SOUTH:
            // Front is bottom edge (horizontal line), vehicle extends upward (-x)
            // Find the leftmost point (min y) on the front line
            {
                uint16_t front_x = front.start.x;
                uint16_t front_y_min = front.start.y < front.end.y ? front.start.y : front.end.y;
                for (int row = 0; row < size.height; row++) {
                    for (int col = 0; col < size.width; col++) {
                        wchar_t ch = repr[row][col];
                        int screen_x = front_x - (size.height - 1 - row);
                        int screen_y = front_y_min + col;
                        mvwaddnwstr(win, screen_x, screen_y, &ch, 1);
                    }
                }
            }
            break;

        case CARDINAL_DIRECTION_EAST:
            // Front is right edge (vertical line), vehicle extends leftward (-y)
            // Find the topmost point (min x) on the front line
            {
                uint16_t front_y = front.start.y;
                uint16_t front_x_min = front.start.x < front.end.x ? front.start.x : front.end.x;
                for (int row = 0; row < size.height; row++) {
                    for (int col = 0; col < size.width; col++) {
                        wchar_t ch = repr[row][col];
                        int screen_x = front_x_min + row;
                        int screen_y = front_y - (size.width - 1 - col);
                        mvwaddnwstr(win, screen_x, screen_y, &ch, 1);
                    }
                }
            }
            break;

        case CARDINAL_DIRECTION_WEST:
            // Front is left edge (vertical line), vehicle extends rightward (+y)
            // Find the topmost point (min x) on the front line
            {
                uint16_t front_y = front.start.y;
                uint16_t front_x_min = front.start.x < front.end.x ? front.start.x : front.end.x;
                for (int row = 0; row < size.height; row++) {
                    for (int col = 0; col < size.width; col++) {
                        wchar_t ch = repr[row][col];
                        int screen_x = front_x_min + row;
                        int screen_y = front_y + col;
                        mvwaddnwstr(win, screen_x, screen_y, &ch, 1);
                    }
                }
            }
            break;

        default:
            assert(false);
            break;
    }

    UNWRAP_RESULT(wattroff(win, COLOR_PAIR(vehicle->color)));
}

void game_view_refresh_vehicles(SessionView* view) {
    if (view->vehicle_manager == NULL) {
        return;
    }

    Vehicle* vehicle = view->vehicle_manager->active_head;
    while (vehicle != NULL) {
        game_view_draw_vehicle(&view->middle.content_win, vehicle, TERM_COLOR_TRANSPARENT);
        vehicle = vehicle->next;
    }

    if (view->vehicle_manager->manual_vehicle_control) {
        Vehicle* manual_vehicle = view->vehicle_manager->manual_vehicle;
        if (manual_vehicle != NULL) {
            game_view_draw_vehicle(&view->middle.content_win, manual_vehicle, TERM_COLOR_BLACK);
        }
    }

    UNWRAP_RESULT(wnoutrefresh(view->middle.content_win.win));
}

void game_view_refresh_occupancy(SessionView* view) {
    wchar_t block = L'█';
    TermColor color = TERM_COLOR_RED;

    // Iterate through all map cells to find parking slots
    for (uint16_t x = 0; x < view->map->size.height; x++) {
        for (uint16_t y = 0; y < view->map->size.width; y++) {
            Cell* cell = &view->map->cells[x][y];

            // Check if this is a parking slot cell
            if (cell->type == PARKING_SLOT) {
                ParkingSlot* slot = cell->data.parking_slot.parking_slot;
                if (slot != NULL && slot->slot.occupied) {
                    // Draw red block on this occupied parking slot position
                    UNWRAP_RESULT(wattron(view->middle.content_win.win, COLOR_PAIR(color)));
                    UNWRAP_RESULT(mvwaddnwstr(view->middle.content_win.win, x, y, &block, 1));
                    UNWRAP_RESULT(wattroff(view->middle.content_win.win, COLOR_PAIR(color)));
                }
            }
        }
    }

    UNWRAP_RESULT(wnoutrefresh(view->middle.content_win.win));
}

wchar_t* get_hud_window_value(Arena* arena,
                              HUDWindowKind kind,
                              const HUDData* hud_data,
                              size_t max_length) {
    wchar_t* value = arena_alloc(arena, max_length);
    switch (kind) {
        case HUD_WINDOW_BALANCE:;
            swprintf(value, max_length, L"$%.2f", *hud_data->balance);
            break;
        case HUD_WINDOW_PLACES:;
            swprintf(
              value, max_length, L"%d / %d", *hud_data->occupied_places, *hud_data->total_places);
            break;
        case HUD_WINDOW_SATISFACTION:;
            swprintf(value, max_length, L"%.0f%%", *hud_data->satisfaction * 100);
            break;
        case HUD_WINDOW_TIME:
            swprintf(value, max_length, L"Time : %d s", *hud_data->time);
            break;
    }
    return value;
}
