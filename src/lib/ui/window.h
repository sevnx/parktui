#pragma once

#include "lib/ncurses/ncurses_portable.h"
#include <stdint.h>

#include "lib/alloc/arena.h"
#include "lib/coords/position.h"
#include "lib/coords/size.h"
#include "terminal.h"

#define WINDOW_TITLE_MAX_LENGTH 16 // 15 characters + null terminator
#define WINDOW_BORDER_WIDTH 1

typedef struct {
    TermColor color;
} BorderConfig;

typedef struct {
    Position position;
    Size size;
    WINDOW* win;
} ParkTuiInnerWindow;

typedef struct ParkTuiWindow ParkTuiWindow;

// After discussions, Dynamic tree for adding childs with a hierarchy system
// isn't useful and mandatory. For now we initialize the number of childs when creating a parent.
typedef struct ParkTuiWindow {
    ParkTuiInnerWindow outer_win;
    ParkTuiInnerWindow content_win;
    wchar_t title[WINDOW_TITLE_MAX_LENGTH];
    uint8_t nb_child;
    uint8_t max_childs;
    ParkTuiWindow** childs;
    bool has_border_padding;
} ParkTuiWindow;

void window_init(ParkTuiWindow* window,
                 Arena* arena,
                 Size size,
                 Position position,
                 const wchar_t* title,
                 uint8_t max_childs,
                 bool has_border_padding);

void window_draw_border(const ParkTuiWindow* window, BorderConfig border_config);

void window_destroy(ParkTuiWindow* window);

void window_add_child(ParkTuiWindow* parent,
                      Arena* arena,
                      Size size,
                      Position position,
                      const wchar_t* title,
                      uint8_t max_childs,
                      bool has_border_padding);

void window_set_child(ParkTuiWindow* parent,
                          Arena* arena,
                          uint8_t index,
                          Size size,
                          Position position,
                          const wchar_t* title,
                          uint8_t max_childs,
                          bool has_border_padding);
