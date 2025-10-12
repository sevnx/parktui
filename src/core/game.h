#pragma once

#include "../ui/view.h"
#include "../ui/size.h"

typedef struct {
    ParkTuiSize term_size;
    ParkTuiView* current;
    ViewKind previous_kind;
} Game;

void game_init(Game* game);

void game_start(Game* game);

void game_cleanup(Game* game);
