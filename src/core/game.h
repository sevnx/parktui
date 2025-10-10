#pragma once

#include "../interface/screen.h"

typedef struct {
    int term_x;
    int term_y;
    ParkTuiScreen* current_screen;
    ScreenKind previous_screen_kind;
} Game;

void init_game(Game* game);

void start_game(Game* game);

void cleanup_game(Game* game);
