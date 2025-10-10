#pragma once

#include <ncurses.h>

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
    int height;
    int width;
    int start_y;
    int start_x;
    char title[WINDOW_TITLE_MAX_LENGTH];
    BorderConfig border_config;
} ParkTuiWindow;

void init_window(ParkTuiWindow* window,
                 int height,
                 int width,
                 int start_y,
                 int start_x,
                 BorderConfig border_config,
                 const char* title,
                 const int title_length);

void draw_window(ParkTuiWindow* window);

void destroy_window(ParkTuiWindow* window);
