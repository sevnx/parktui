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

void init_border_config(BorderConfig* border_config, int width, TermColor color);

typedef struct {
    WINDOW* outer_win;
    WINDOW* content_win;
    ParkTuiPosition position;
    ParkTuiSize content_size;
    ParkTuiSize size;
    char title[WINDOW_TITLE_MAX_LENGTH];
    BorderConfig border_config;
} ParkTuiWindow;

void init_window(ParkTuiWindow* window,
                 ParkTuiSize size,
                 ParkTuiPosition position,
                 BorderConfig border_config,
                 const char* title,
                 const int title_length);

void draw_window(ParkTuiWindow* window);

void destroy_window(ParkTuiWindow* window);
