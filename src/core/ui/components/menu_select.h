#pragma once

#include "lib/ui/terminal.h"
#include "lib/ui/window.h"
#include <stdbool.h>

typedef struct {
    ParkTuiWindow window;
    TermColor selected_color;
    int8_t* selected_option;
    int8_t previous_option;
    uint8_t max_options;
    const wchar_t* (*get_option_string)(void* context, int8_t option);
    void* context;
} MenuSelect;

#define MENU_SELECT_NONE_OPTION -1

void menu_select_init_data(MenuSelect* menu_select,
                           int8_t* selected_option,
                           uint8_t max_options,
                           TermColor selected_color,
                           const wchar_t* (*get_option_string)(void* context, int8_t option),
                           void* context);

void menu_select_init_windows(MenuSelect* menu_select, Arena* arena, Size size, Position position);

void menu_select_draw(MenuSelect* menu_select, Arena* frame);

void menu_select_refresh(MenuSelect* menu_select, Arena* frame);

void menu_select_cleanup(MenuSelect* menu_select);

bool menu_select_handle_input(MenuSelect* menu_select, int ch);
