#include "upgrade_menu_select.h"
#include "lib/error/unwrap.h"
#include "lib/ui/text.h"
#include <stdint.h>
#include <wchar.h>

#define UPGRADE_TITLE_HEIGHT 1
#define UPGRADE_SEPARATOR_HEIGHT 1
#define UPGRADE_DESCRIPTION_HEIGHT 2
#define UPGRADE_PRICE_HEIGHT 1

#define UPGRADE_MENU_SELECT_OPTIONS_HORIZONTAL_SPACING 1
#define UPGRADE_MENU_SELECT_OPTIONS_COLUMN 3
#define UPGRADE_MENU_SELECT_OPTIONS_ROW 2

void upgrade_draw_card_content(ParkTuiWindow* win, Arena* frame, Upgrade* upgrade);

void upgrade_menu_select_init_data(UpgradeMenuSelect* upgrade_menu_select,
                                   int8_t* selected_option,
                                   TermColor selected_color,
                                   Upgrade* upgrades,
                                   uint8_t total_upgrades) {
    upgrade_menu_select->upgrades = upgrades;
    upgrade_menu_select->selected_color = selected_color;
    upgrade_menu_select->selected_option = selected_option;
    upgrade_menu_select->max_options =
      UPGRADE_MENU_SELECT_OPTIONS_COLUMN * UPGRADE_MENU_SELECT_OPTIONS_ROW;
    upgrade_menu_select->total_upgrades = total_upgrades;
    upgrade_menu_select->start_index = 0;
    upgrade_menu_select->grid_index = 0;
    upgrade_menu_select->previous_grid_index = UPGRADE_MENU_SELECT_NONE;
    *upgrade_menu_select->selected_option = 0;
}

void upgrade_menu_select_init_windows(UpgradeMenuSelect* menu,
                                      Arena* arena,
                                      Size size,
                                      Position position) {
    const uint16_t options_spacing =
      UPGRADE_MENU_SELECT_OPTIONS_HORIZONTAL_SPACING * (UPGRADE_MENU_SELECT_OPTIONS_COLUMN - 1);
    const uint16_t card_width = (size.width - options_spacing) / UPGRADE_MENU_SELECT_OPTIONS_COLUMN;
    const uint16_t card_height = size.height / UPGRADE_MENU_SELECT_OPTIONS_ROW;

    window_init(&menu->window, arena, size, position, L"", menu->max_options, false);

    for (uint8_t row = 0; row < UPGRADE_MENU_SELECT_OPTIONS_ROW; row++) {
        for (uint8_t col = 0; col < UPGRADE_MENU_SELECT_OPTIONS_COLUMN; col++) {
            uint8_t option_index = row * UPGRADE_MENU_SELECT_OPTIONS_COLUMN + col;
            if (option_index >= menu->max_options) {
                break;
            }

            uint16_t x_pos = col * (card_width + UPGRADE_MENU_SELECT_OPTIONS_HORIZONTAL_SPACING);
            uint16_t y_pos = row * card_height;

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
}

void upgrade_menu_select_draw(UpgradeMenuSelect* menu, Arena* frame) {
    (void)menu;
    (void)frame;
}

void upgrade_menu_select_refresh(UpgradeMenuSelect* menu, Arena* frame) {
    for (int8_t option = 0; option < menu->max_options; option++) {
        uint8_t upgrade_index = (uint8_t)(menu->start_index + option);

        if (upgrade_index >= menu->total_upgrades) {
            break;
        }

        TermColor border_color =
          (option == menu->grid_index) ? menu->selected_color : TERM_COLOR_WHITE;

        window_draw_border(menu->window.childs[option], (BorderConfig){ .color = border_color });
        UNWRAP_RESULT(werase(menu->window.childs[option]->content_win.win));
        upgrade_draw_card_content(
          menu->window.childs[option], frame, &menu->upgrades[upgrade_index]);
    }
}

void upgrade_menu_select_cleanup(UpgradeMenuSelect* menu) {
    window_destroy(&menu->window);
}

bool upgrade_menu_select_handle_input(UpgradeMenuSelect* menu, int ch) {
    int current = menu->grid_index;
    int cols = UPGRADE_MENU_SELECT_OPTIONS_COLUMN;
    int max_visible = menu->max_options;
    size_t total = menu->total_upgrades;

    int row = current / cols;
    int col = current % cols;

    int target = current;

    switch (ch) {
        case KEY_LEFT:
        case 'h':
            if (col > 0) {
                target = current - 1;
            }
            break;

        case KEY_RIGHT:
        case 'l':
            if (col + 1 < cols) {
                int candidate = current + 1;
                size_t candidate_index = menu->start_index + candidate;
                if (candidate < max_visible && candidate_index < total) {
                    target = candidate;
                }
            }
            break;

        case KEY_UP:
        case 'k':
            if (row > 0) {
                int candidate = current - cols;
                if (candidate >= 0) {
                    target = candidate;
                }
            } else if (menu->start_index > 0) {
                menu->start_index--;
                // Mettre à jour selected_option avec le nouvel index absolu
                *menu->selected_option = menu->grid_index + menu->start_index;
                return true;
            }
            break;

        case KEY_DOWN:
        case 'j': {
            int num_rows = (max_visible + cols - 1) / cols;
            if (row + 1 < num_rows) {
                int candidate = current + cols;
                size_t candidate_index = menu->start_index + candidate;
                if (candidate < max_visible && candidate_index < total) {
                    target = candidate;
                }
            } else if (menu->start_index + max_visible < total) {
                menu->start_index++;
                // Mettre à jour selected_option avec le nouvel index absolu
                *menu->selected_option = menu->grid_index + menu->start_index;
                return true;
            }
            break;
        }

        default:
            return false;
    }

    if (target != current) {
        menu->previous_grid_index = current;
        menu->grid_index = target;
        *menu->selected_option = menu->grid_index + menu->start_index;
        return true;
    }

    return false;
}

void upgrade_draw_card_content(ParkTuiWindow* win, Arena* frame, Upgrade* upgrade) {
    werase(win->content_win.win);

    int content_height = win->content_win.size.height;
    int content_width = win->content_win.size.width;

    const uint16_t TITLE_VERTICAL_PADDING = 1;
    const uint16_t PRICE_VERTICAL_PADDING = 1;
    const uint16_t DESC_VERTICAL_PADDING = 1;

    const uint16_t TITLE_Y = TITLE_VERTICAL_PADDING;
    TextConfig title_config = { .vertical_alignment = TEXT_VERTICAL_ABSOLUTE,
                                .horizontal_alignment = TEXT_HORIZONTAL_CENTER,
                                .absolute = { .x = 0, .y = TITLE_Y } };

    const uint16_t TITLE_SEPARATOR_Y = (uint16_t)(TITLE_Y + TITLE_VERTICAL_PADDING + 1);
    for (uint16_t x = 0; x < content_width; x++) {
        mvwaddch(win->content_win.win, TITLE_SEPARATOR_Y, x, ACS_HLINE);
    }

    const uint16_t DESC_START_Y = (uint16_t)(TITLE_SEPARATOR_Y + 1 + DESC_VERTICAL_PADDING);
    TextConfig desc_config = { .vertical_alignment = TEXT_VERTICAL_ABSOLUTE,
                               .horizontal_alignment = TEXT_HORIZONTAL_CENTER,
                               .absolute = { .x = 0, .y = DESC_START_Y } };

    const uint16_t PRICE_Y = (uint16_t)(content_height - 1 - PRICE_VERTICAL_PADDING);
    TextConfig price_config = { .vertical_alignment = TEXT_VERTICAL_ABSOLUTE,
                                .horizontal_alignment = TEXT_HORIZONTAL_CENTER,
                                .absolute = { .x = 0, .y = PRICE_Y } };

    const uint16_t PRICE_SEPARATOR_Y = (uint16_t)(PRICE_Y - PRICE_VERTICAL_PADDING - 1);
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
    text_draw(frame, win, &price_config, L"Price: %2$.2f$", upgrade->description->price);
}
