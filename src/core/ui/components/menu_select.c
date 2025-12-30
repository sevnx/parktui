#include "menu_select.h"
#include "lib/error/unwrap.h"
#include "lib/ui/text.h"
#include "lib/utils/math.h"
#include <wchar.h>

static const wchar_t MENU_SELECT_FORMAT[] = L" > %ls < ";
// Doesn't count the format
static const size_t MENU_SELECT_FORMAT_LENGTH = 6;

void menu_select_init_data(MenuSelect* menu_select,
                           int8_t* selected_option,
                           uint8_t max_options,
                           TermColor selected_color,
                           const wchar_t* (*get_option_string)(void* context, int8_t option),
                           void* context) {
    menu_select->get_option_string = get_option_string;
    menu_select->selected_color = selected_color;
    menu_select->selected_option = selected_option;
    menu_select->max_options = max_options;
    menu_select->previous_option = MENU_SELECT_NONE_OPTION;
    menu_select->context = context;
}

void menu_select_init_windows(MenuSelect* menu_select, Arena* arena, Size size, Position position) {
    // Window initialization
    uint16_t max_option_length = 0;
    for (int8_t option = 0; option < menu_select->max_options; option++) {
        const wchar_t* option_string = menu_select->get_option_string(menu_select->context, option);
        int option_width = wcswidth(option_string, wcslen(option_string));
        max_option_length = MAX(max_option_length, (uint16_t)option_width);
    }
    const uint16_t window_width =
      (uint16_t)(max_option_length + MENU_SELECT_FORMAT_LENGTH + WINDOW_BORDER_WIDTH * 2);

    const uint16_t option_height = 1 + WINDOW_BORDER_WIDTH * 2;
    const uint16_t window_height = menu_select->max_options * option_height;

    const uint16_t window_x_position = (uint16_t)(position.x + (size.width - window_width) / 2);
    const uint16_t window_y_position = (uint16_t)(position.y + (size.height - window_height) / 2);

    Size window_size = (Size){ .width = window_width, .height = window_height };
    Position window_position = (Position){ .x = window_x_position, .y = window_y_position };
    window_init(&menu_select->window,
                arena,
                window_size,
                window_position,
                L"",
                menu_select->max_options,
                false);

    for (uint8_t i = 0; i < menu_select->max_options; i++) {
        Size option_size = (Size){ .width = window_width, .height = option_height };
        Position option_position = (Position){ .x = 0, .y = i * option_height };
        window_add_child(&menu_select->window, arena, option_size, option_position, L"", 0, true);
    }
}

void menu_select_draw(MenuSelect* menu_select, Arena* frame) {
    TextConfig text_config = (TextConfig){ .vertical_alignment = TEXT_VERTICAL_ABSOLUTE,
                                           .horizontal_alignment = TEXT_HORIZONTAL_CENTER,
                                           .absolute = { .x = 0, .y = 0 } };
    for (int8_t option = 0; option < menu_select->max_options; option++) {
        window_draw_border(menu_select->window.childs[option],
                           (BorderConfig){ .color = TERM_COLOR_WHITE });
        text_draw(frame,
                  menu_select->window.childs[option],
                  &text_config,
                  L"%ls",
                  menu_select->get_option_string(menu_select->context, option));
    }
}

void menu_select_refresh(MenuSelect* menu_select, Arena* frame) {
    TextConfig text_config = (TextConfig){ .vertical_alignment = TEXT_VERTICAL_ABSOLUTE,
                                           .horizontal_alignment = TEXT_HORIZONTAL_CENTER,
                                           .absolute = { .x = 0, .y = 0 } };

    // Draw selected option
    window_draw_border(menu_select->window.childs[*menu_select->selected_option],
                       (BorderConfig){ .color = menu_select->selected_color });
    text_draw(frame,
              menu_select->window.childs[*menu_select->selected_option],
              &text_config,
              MENU_SELECT_FORMAT,
              menu_select->get_option_string(menu_select->context, *menu_select->selected_option));

    // Draw previous option
    if (menu_select->previous_option != MENU_SELECT_NONE_OPTION) {
        window_draw_border(menu_select->window.childs[menu_select->previous_option],
                           (BorderConfig){ .color = TERM_COLOR_WHITE });
        UNWRAP_RESULT(
          werase(menu_select->window.childs[menu_select->previous_option]->content_win.win));
        text_draw(
          frame,
          menu_select->window.childs[menu_select->previous_option],
          &text_config,
          L"%ls",
          menu_select->get_option_string(menu_select->context, menu_select->previous_option));
    }
}

void menu_select_cleanup(MenuSelect* menu_select) {
    window_destroy(&menu_select->window);
}

bool menu_select_handle_input(MenuSelect* menu_select, int ch) {
    switch (ch) {
        case KEY_LEFT:
        case KEY_UP:
        case 'k':
        case 'h':
            if (*menu_select->selected_option > 0) {
                menu_select->previous_option = *menu_select->selected_option;
                *menu_select->selected_option = (*menu_select->selected_option - 1);
                return true;
            }
            break;
        case KEY_RIGHT:
        case KEY_DOWN:
        case 'j':
        case 'l':
            if (*menu_select->selected_option < menu_select->max_options - 1) {
                menu_select->previous_option = *menu_select->selected_option;
                *menu_select->selected_option = (*menu_select->selected_option + 1);
                return true;
            }
            break;
        default:
            break;
    }
    return false;
}
