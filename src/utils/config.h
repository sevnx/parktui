#pragma once
#include <ncurses.h>

typedef enum { QUIT } ACTION;

static const int keymap[] = {
	[QUIT] = KEY_F(10),
};
