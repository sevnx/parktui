#pragma once

#include "../interface/screen.h"
#include "../interface/size.h"

typedef struct {
    ParkTuiSize term_size;
    ParkTuiScreen* current_screen;
    ScreenKind previous_screen_kind;
} Game;

void init_game(Game* game);

void start_game(Game* game);

void cleanup_game(Game* game);
