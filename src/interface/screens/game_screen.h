#pragma once

#include "../screen.h"
#include "../window.h"

#define TOP_BAR_SECTION_COUNT 4
#define TOP_BAR_HEIGHT 3
#define STATUS_BAR_HEIGHT 3

typedef struct {
    ParkTuiWindow* sections;
    char** labels;
    char** values;
    int section_count;
} GameScreenTopBar;

typedef struct {
    GameScreenTopBar top_bar;
    ParkTuiWindow middle;
    ParkTuiWindow status_bar;
    int count;
} GameScreen;

static const char* top_bar_labels[] = { "FIRST", "SECOND", "THIRD", "FOURTH" };

void init_game_screen_top_bar(GameScreenTopBar* top_bar,
                              const char* labels[],
                              const char* values[],
                              int section_count,
                              int width,
                              int start_x,
                              int start_y);

void update_game_screen_top_bar(GameScreenTopBar* top_bar, const char* values[]);

void init_game_screen(GameScreen* screen,
                      const char* top_bar_values[],
                      int width,
                      int height,
                      int start_x,
                      int start_y);

void cleanup_game_screen(void* screen_ptr);

void initital_draw_game_screen(void* screen_ptr);

void refresh_draw_game_screen(void* screen_ptr);

void handle_game_screen_input(void* screen_ptr, Action* action, int ch);
