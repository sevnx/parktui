#pragma once

#include <ncurses.h>

#include "position.h"
#include "size.h"
#include "terminal.h"

#define WINDOW_TITLE_MAX_LENGTH 16 // 15 characters + null terminator

typedef struct {
    int width;
    TermColor color;
} BorderConfig;

void border_config_init(BorderConfig* border_config, int width, TermColor color);

typedef struct {
    WINDOW* outer_win;
    WINDOW* content_win;
    Position position;
    Size content_size;
    Size size;
    char title[WINDOW_TITLE_MAX_LENGTH];
    BorderConfig border_config;
} ParkTuiWindow;

void window_init(ParkTuiWindow* window,
                 Size size,
                 Position position,
                 BorderConfig border_config,
                 const char* title);

void window_draw(const ParkTuiWindow* window);

void window_destroy(ParkTuiWindow* window);
