#include "upgrade_menu_select.h"
#include "lib/error/unwrap.h"
#include "lib/ui/terminal.h"
#include "lib/ui/text.h"
#include "lib/ui/window.h"
#include <stdint.h>

#define UPGRADE_MENU_SELECT_OPTIONS_HORIZONTAL_SPACING 1
#define UPGRADE_MENU_SELECT_OPTIONS_COLUMN 3
#define UPGRADE_MENU_SELECT_OPTIONS_ROW 2
#define UPGRADE_MENU_SELECT_INDICATOR_HEIGHT 3

void upgrade_draw_card_content(ParkTuiWindow* win, Arena* frame, Upgrade* upgrade, double balance);

void upgrade_menu_select_init_data(UpgradeMenuSelect* upgrade_menu_select,
                                   uint8_t* selected_option,
                                   TermColor selected_color,
                                   Upgrade* upgrades,
                                   uint8_t total_upgrades,
                                   double* balance) {
    upgrade_menu_select->upgrades = upgrades;
    upgrade_menu_select->selected_color = selected_color;
    upgrade_menu_select->selected_option = selected_option;
    upgrade_menu_select->max_options =
      UPGRADE_MENU_SELECT_OPTIONS_COLUMN * UPGRADE_MENU_SELECT_OPTIONS_ROW;
    upgrade_menu_select->total_upgrades = total_upgrades;
    upgrade_menu_select->grid_index = 0;
    *upgrade_menu_select->selected_option = 0;
    upgrade_menu_select->balance = balance;
}

void upgrade_menu_select_init_windows(UpgradeMenuSelect* menu,
                                      Arena* arena,
                                      Size size,
                                      Position position) {
    window_init(&menu->indicator_top,
                arena,
                (Size){ .width = size.width, .height = UPGRADE_MENU_SELECT_INDICATOR_HEIGHT },
                position,
                L"",
                0,
                true);

    const uint16_t grid_height = size.height - (2 * UPGRADE_MENU_SELECT_INDICATOR_HEIGHT);
    const Position grid_position = { .x = position.x,
                                     .y = position.y + UPGRADE_MENU_SELECT_INDICATOR_HEIGHT };

    const uint16_t options_spacing =
      UPGRADE_MENU_SELECT_OPTIONS_HORIZONTAL_SPACING * (UPGRADE_MENU_SELECT_OPTIONS_COLUMN - 1);
    const uint16_t card_width =
      (uint16_t)((size.width - options_spacing) / UPGRADE_MENU_SELECT_OPTIONS_COLUMN);
    const uint16_t card_height = (uint16_t)(grid_height / UPGRADE_MENU_SELECT_OPTIONS_ROW);

    window_init(&menu->window,
                arena,
                (Size){ .width = size.width, .height = grid_height },
                grid_position,
                L"",
                menu->max_options,
                false);

    for (uint8_t row = 0; row < UPGRADE_MENU_SELECT_OPTIONS_ROW; row++) {
        for (uint8_t col = 0; col < UPGRADE_MENU_SELECT_OPTIONS_COLUMN; col++) {
            uint8_t option_index = (uint8_t)(row * UPGRADE_MENU_SELECT_OPTIONS_COLUMN + col);
            if (option_index >= menu->max_options) {
                break;
            }

            uint16_t x_pos =
              (uint16_t)(col * (card_width + UPGRADE_MENU_SELECT_OPTIONS_HORIZONTAL_SPACING));
            uint16_t y_pos = (uint16_t)(row * card_height);

            Size option_size = (Size){ .width = card_width, .height = card_height };

            window_add_child(&menu->window,
                             arena,
                             option_size,
                             (Position){ .x = x_pos, .y = y_pos },
                             L"",
                             0,
                             true);
        }
    }

    window_init(&menu->indicator_bottom,
                arena,
                (Size){ .width = size.width, .height = UPGRADE_MENU_SELECT_INDICATOR_HEIGHT },
                (Position){ .x = position.x, .y = (uint16_t)(grid_position.y + grid_height - 1) },
                L"",
                0,
                true);
}

void upgrade_menu_select_draw(UpgradeMenuSelect* menu, Arena* frame) {
    (void)menu;
    (void)frame;
}

void upgrade_menu_select_refresh(UpgradeMenuSelect* menu, Arena* frame) {
    uint8_t start_row =
      (uint8_t)((*menu->selected_option - menu->grid_index) / UPGRADE_MENU_SELECT_OPTIONS_COLUMN);

    werase(menu->indicator_top.outer_win.win);
    if (start_row > 0) {
        window_draw_border(&menu->indicator_top, (BorderConfig){ .color = TERM_COLOR_WHITE });
        TextConfig arrow_config = { .vertical_alignment = TEXT_VERTICAL_CENTER,
                                    .horizontal_alignment = TEXT_HORIZONTAL_CENTER };
        text_draw(frame, &menu->indicator_top, &arrow_config, L"▲");
    }
    UNWRAP_RESULT(wnoutrefresh(menu->indicator_top.outer_win.win));

    const uint8_t total_rows = menu->total_upgrades / UPGRADE_MENU_SELECT_OPTIONS_COLUMN;
    werase(menu->indicator_bottom.outer_win.win);
    if (start_row + 1 < total_rows) {
        window_draw_border(&menu->indicator_bottom, (BorderConfig){ .color = TERM_COLOR_WHITE });
        TextConfig arrow_config = { .vertical_alignment = TEXT_VERTICAL_CENTER,
                                    .horizontal_alignment = TEXT_HORIZONTAL_CENTER };
        text_draw(frame, &menu->indicator_bottom, &arrow_config, L"▼");
    } else {
        window_draw_border(&menu->indicator_bottom,
                           (BorderConfig){ .color = TERM_COLOR_TRANSPARENT });
    }
    UNWRAP_RESULT(wnoutrefresh(menu->indicator_bottom.outer_win.win));

    for (int8_t option = 0; option < menu->max_options; option++) {
        ParkTuiWindow* window = menu->window.childs[option];
        uint8_t upgrade_index = (uint8_t)(start_row * UPGRADE_MENU_SELECT_OPTIONS_COLUMN + option);

        if (upgrade_index >= menu->total_upgrades) {
            werase(window->outer_win.win);
            UNWRAP_RESULT(wnoutrefresh(window->outer_win.win));
        } else {
            TermColor border_color =
              (option == menu->grid_index) ? menu->selected_color : TERM_COLOR_WHITE;

            window_draw_border(window, (BorderConfig){ .color = border_color });
            UNWRAP_RESULT(werase(window->content_win.win));
            upgrade_draw_card_content(
              window, frame, &menu->upgrades[upgrade_index], *menu->balance);
        }
    }
}

void upgrade_menu_select_cleanup(UpgradeMenuSelect* menu) {
    window_destroy(&menu->window);
    window_destroy(&menu->indicator_top);
    window_destroy(&menu->indicator_bottom);
}

bool upgrade_menu_select_handle_input(UpgradeMenuSelect* menu, int ch) {
    uint8_t current = *menu->selected_option;
    uint8_t total = menu->total_upgrades;

    int8_t target_grid = (int8_t)menu->grid_index;
    uint8_t target = current;

    switch (ch) {
        case KEY_LEFT:
        case 'h':
            if (current > 0) {
                target = current - 1;
                target_grid -= 1;
            }
            break;
        case KEY_RIGHT:
        case 'l':
            target = current + 1;
            target_grid += 1;
            break;
        case KEY_UP:
        case 'k':
            if (current >= UPGRADE_MENU_SELECT_OPTIONS_COLUMN) {
                target = current - UPGRADE_MENU_SELECT_OPTIONS_COLUMN;
                target_grid -= UPGRADE_MENU_SELECT_OPTIONS_COLUMN;
            }
            break;
        case KEY_DOWN:
        case 'j':
            uint8_t next = current + UPGRADE_MENU_SELECT_OPTIONS_COLUMN;
            if (next < total) {
                target = next;
                target_grid += UPGRADE_MENU_SELECT_OPTIONS_COLUMN;
            } else {
                target = total - 1;
                target_grid =
                  (UPGRADE_MENU_SELECT_OPTIONS_ROW - 1) * UPGRADE_MENU_SELECT_OPTIONS_COLUMN +
                  (target % UPGRADE_MENU_SELECT_OPTIONS_COLUMN);
            }
            break;
        default:
            return false;
    }

    if (target != current && target < total) {
        if (target_grid >= menu->max_options) {
            target_grid -= UPGRADE_MENU_SELECT_OPTIONS_COLUMN;
        } else if (target_grid < 0) {
            target_grid += UPGRADE_MENU_SELECT_OPTIONS_COLUMN;
        }
        menu->grid_index = (uint8_t)target_grid;
        *menu->selected_option = target;
        return true;
    }
    return false;
}

void upgrade_draw_card_content(ParkTuiWindow* win, Arena* frame, Upgrade* upgrade, double balance) {
    werase(win->content_win.win);

    int content_height = win->content_win.size.height;
    int content_width = win->content_win.size.width;

    const uint16_t DESC_VERTICAL_PADDING = 1;

    TextConfig title_config = { .vertical_alignment = TEXT_VERTICAL_ABSOLUTE,
                                .horizontal_alignment = TEXT_HORIZONTAL_CENTER,
                                .absolute = { .x = 0, .y = 0 } };

    const uint16_t TITLE_SEPARATOR_Y = 1;
    for (uint16_t x = 0; x < content_width; x++) {
        mvwaddch(win->content_win.win, TITLE_SEPARATOR_Y, x, ACS_HLINE);
    }

    const uint16_t DESC_START_Y = (uint16_t)(TITLE_SEPARATOR_Y + 1 + DESC_VERTICAL_PADDING);
    TextConfig desc_config = { .vertical_alignment = TEXT_VERTICAL_ABSOLUTE,
                               .horizontal_alignment = TEXT_HORIZONTAL_ABSOLUTE,
                               .absolute = { .x = 1, .y = DESC_START_Y },
                               .wrap = true };

    const uint16_t PRICE_Y = (uint16_t)(content_height - 1);
    TextConfig price_config = { .vertical_alignment = TEXT_VERTICAL_ABSOLUTE,
                                .horizontal_alignment = TEXT_HORIZONTAL_CENTER,
                                .absolute = { .x = 0, .y = PRICE_Y } };

    const uint16_t PRICE_SEPARATOR_Y = (uint16_t)(PRICE_Y - 1);
    for (uint16_t x = 0; x < content_width; x++) {
        mvwaddch(win->content_win.win, PRICE_SEPARATOR_Y, x, ACS_HLINE);
    }

    text_draw(frame,
              win,
              &title_config,
              L"%ls (%u/%u)",
              upgrade->description->title,
              upgrade->current_level,
              upgrade->description->max_level);
    text_draw(frame, win, &desc_config, L"%ls", upgrade->description->description);

    if (upgrade->current_level >= upgrade->description->max_level) {
        UNWRAP_RESULT(wattron(win->content_win.win, COLOR_PAIR(TERM_COLOR_RED)));
        text_draw(frame, win, &price_config, L"MAX LEVEL REACHED");
        UNWRAP_RESULT(wattroff(win->content_win.win, COLOR_PAIR(TERM_COLOR_RED)));
    } else if (balance < upgrade->current_price) {
        UNWRAP_RESULT(wattron(win->content_win.win, COLOR_PAIR(TERM_COLOR_RED)));
        text_draw(frame, win, &price_config, L"%2$.2f$", upgrade->current_price);
        UNWRAP_RESULT(wattroff(win->content_win.win, COLOR_PAIR(TERM_COLOR_RED)));
    } else {
        text_draw(frame, win, &price_config, L"%2$.2f$", upgrade->current_price);
    }
}
