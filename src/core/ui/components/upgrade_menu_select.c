#include "upgrade_menu_select.h"
#include "lib/error/unwrap.h"
#include "lib/ui/text.h"
#include "lib/utils/math.h"
#include <wchar.h>

#define UPGRADE_TITLE_HEIGHT 1
#define UPGRADE_SEPARATOR_HEIGHT 1
#define UPGRADE_DESCRIPTION_HEIGHT 2
#define UPGRADE_PRICE_HEIGHT 1

#define UPGRADE_MENU_COLUMNS 2
#define UPGRADE_MENU_COLUMN_SPACING 2

void upgrade_draw_card_content(ParkTuiWindow* win, Arena* frame, Upgrade* upgrade);

void upgrade_menu_select_init_data(UpgradeMenuSelect* upgrade_menu_select,
                                   int8_t* selected_option,
                                   uint8_t max_options,
                                   size_t total_upgrades,
                                   TermColor selected_color,
                                   Upgrade* upgrades) {
    upgrade_menu_select->upgrades = upgrades;
    upgrade_menu_select->selected_color = selected_color;
    upgrade_menu_select->selected_option = selected_option;
    upgrade_menu_select->max_options = max_options;
    upgrade_menu_select->total_upgrades = total_upgrades;
    upgrade_menu_select->start_index = 0;
    upgrade_menu_select->grid_index = 0;
    upgrade_menu_select->previous_grid_index = UPGRADE_MENU_SELECT_NONE;
    
    // Initialiser selected_option à l'index absolu (grid_index + start_index)
    *upgrade_menu_select->selected_option = upgrade_menu_select->grid_index + upgrade_menu_select->start_index;
}

void upgrade_menu_select_init_windows(UpgradeMenuSelect* menu,
                                      Arena* arena,
                                      Size size,
                                      Position position) {
    uint16_t max_card_width = 0;
    
    for (size_t i = 0; i < menu->total_upgrades; i++) {
        Upgrade* upgrade = &menu->upgrades[i];

        int title_width =
          wcswidth(upgrade->description->title, wcslen(upgrade->description->title));
        int desc_width =
          wcswidth(upgrade->description->description, wcslen(upgrade->description->description));

        wchar_t price_str[32];
        swprintf(price_str, 32, L"Prix: %u$", upgrade->description->price);
        int price_width = wcswidth(price_str, wcslen(price_str));

        int max_content = MAX(title_width, MAX(desc_width, price_width));
        max_card_width = MAX(max_card_width, (uint16_t)max_content);
    }

    const uint16_t card_width = (uint16_t)(max_card_width + WINDOW_BORDER_WIDTH * 2 + 4);

    const uint16_t card_height = UPGRADE_TITLE_HEIGHT + UPGRADE_SEPARATOR_HEIGHT +
                                 UPGRADE_DESCRIPTION_HEIGHT + UPGRADE_SEPARATOR_HEIGHT +
                                 UPGRADE_PRICE_HEIGHT + WINDOW_BORDER_WIDTH * 2;

    const uint8_t num_rows = (menu->max_options + UPGRADE_MENU_COLUMNS - 1) / UPGRADE_MENU_COLUMNS;

    const uint16_t window_width =
      UPGRADE_MENU_COLUMNS * card_width + (UPGRADE_MENU_COLUMNS - 1) * UPGRADE_MENU_COLUMN_SPACING;
    const uint16_t window_height = num_rows * card_height;

    const uint16_t window_x_position = (uint16_t)(position.x + (size.width - window_width) / 2);
    const uint16_t window_y_position = (uint16_t)(position.y + (size.height - window_height) / 2);

    Size window_size = (Size){ .width = window_width, .height = window_height };
    Position window_position = (Position){ .x = window_x_position, .y = window_y_position };

    window_init(&menu->window, arena, window_size, window_position, L"", menu->max_options, false);

    for (uint8_t i = 0; i < menu->max_options; i++) {
        uint8_t col = i % UPGRADE_MENU_COLUMNS;
        uint8_t row = i / UPGRADE_MENU_COLUMNS;

        uint16_t x_pos = col * (card_width + UPGRADE_MENU_COLUMN_SPACING);
        uint16_t y_pos = row * card_height;

        Size option_size = (Size){ .width = card_width, .height = card_height };
        Position option_position = (Position){ .x = x_pos, .y = y_pos };

        window_add_child(&menu->window, arena, option_size, option_position, L"", 0, true);
    }
}

void upgrade_menu_select_draw(UpgradeMenuSelect* menu, Arena* frame) {
    for (int8_t option = 0; option < menu->max_options; option++) {
        size_t upgrade_index = menu->start_index + option;
        
        if (upgrade_index >= menu->total_upgrades) {
            break;
        }
        
        TermColor border_color =
          (option == menu->grid_index) ? menu->selected_color : TERM_COLOR_WHITE;

        window_draw_border(menu->window.childs[option], (BorderConfig){ .color = border_color });

        upgrade_draw_card_content(menu->window.childs[option], frame, &menu->upgrades[upgrade_index]);
    }
}

void upgrade_menu_select_refresh(UpgradeMenuSelect* menu, Arena* frame) {
    for (int8_t option = 0; option < menu->max_options; option++) {
        size_t upgrade_index = menu->start_index + option;
        
        if (upgrade_index >= menu->total_upgrades) {
            break;
        }
        
        TermColor border_color =
          (option == menu->grid_index) ? menu->selected_color : TERM_COLOR_WHITE;

        window_draw_border(menu->window.childs[option], (BorderConfig){ .color = border_color });
        UNWRAP_RESULT(werase(menu->window.childs[option]->content_win.win));
        upgrade_draw_card_content(menu->window.childs[option], frame, &menu->upgrades[upgrade_index]);
    }
}

void upgrade_menu_select_cleanup(UpgradeMenuSelect* menu) {
    window_destroy(&menu->window);
}

bool upgrade_menu_select_handle_input(UpgradeMenuSelect* menu, int ch) {
    int current = menu->grid_index;
    int cols = UPGRADE_MENU_COLUMNS;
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
        // Mettre à jour selected_option avec le nouvel index absolu
        *menu->selected_option = menu->grid_index + menu->start_index;
        return true;
    }

    return false;
}

void upgrade_draw_card_content(ParkTuiWindow* win, Arena* frame, Upgrade* upgrade) {
    werase(win->content_win.win);

    TextConfig title_config = { .vertical_alignment = TEXT_VERTICAL_ABSOLUTE,
                                .horizontal_alignment = TEXT_HORIZONTAL_CENTER,
                                .absolute = { .x = 0, .y = 0 } };

    TextConfig desc_config = { .vertical_alignment = TEXT_VERTICAL_ABSOLUTE,
                               .horizontal_alignment = TEXT_HORIZONTAL_CENTER,
                               .absolute = {
                                 .x = 0, .y = UPGRADE_TITLE_HEIGHT + UPGRADE_SEPARATOR_HEIGHT } };

    TextConfig price_config = { .vertical_alignment = TEXT_VERTICAL_ABSOLUTE,
                                .horizontal_alignment = TEXT_HORIZONTAL_CENTER,
                                .absolute = { .x = 0,
                                              .y = UPGRADE_TITLE_HEIGHT + UPGRADE_SEPARATOR_HEIGHT +
                                                   UPGRADE_DESCRIPTION_HEIGHT +
                                                   UPGRADE_SEPARATOR_HEIGHT } };

    text_draw(frame,
              win,
              &title_config,
              L"%ls (%u/%u)",
              upgrade->description->title,
              upgrade->current_level,
              upgrade->description->max_level);

    int content_width = win->content_win.size.width;

    for (int x = 0; x < content_width; x++) {
        mvwaddch(win->content_win.win, UPGRADE_TITLE_HEIGHT, x, ACS_HLINE);
    }

    int second_separator_y =
      UPGRADE_TITLE_HEIGHT + UPGRADE_SEPARATOR_HEIGHT + UPGRADE_DESCRIPTION_HEIGHT;
    for (int x = 0; x < content_width; x++) {
        mvwaddch(win->content_win.win, second_separator_y, x, ACS_HLINE);
    }

    text_draw(frame, win, &desc_config, L"%ls", upgrade->description->description);

    text_draw(frame, win, &price_config, L"Price: %u$", upgrade->description->price);
}
