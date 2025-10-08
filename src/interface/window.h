#pragma once

#include <ncurses.h>

#include "terminal.h"

#define WINDOW_TITLE_MAX_LENGTH 16 // 15 characters + null terminator

typedef struct {
    WINDOW* outer_win;
    WINDOW* content_win;
    int border_width;
    int height;
    int width;
    int start_y;
    int start_x;
    char title[WINDOW_TITLE_MAX_LENGTH];
    TermColor color;
} ParkTuiWindow;

void init_window(ParkTuiWindow* window,
                 int height,
                 int width,
                 int start_y,
                 int start_x,
                 int border_width,
                 const char* title,
                 const int title_length,
                 TermColor color);

void draw_window(ParkTuiWindow* window);

void destroy_window(ParkTuiWindow* window);
