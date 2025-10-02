#include "screen.h"

void init_screen(ParkTuiScreen* screen, void* screen_ptr, void (*cleanup_screen)(void* screen_ptr), void (*draw_screen)(void* screen_ptr), Action (*handle_input)(void* screen_ptr, int ch))
{
	screen->screen_ptr = screen_ptr;
	screen->cleanup_screen = cleanup_screen;
	screen->draw_screen = draw_screen;
	screen->handle_input = handle_input;
}
