#pragma once

#include "core/fsm/action.h"
#include "core/ui/view_list.h"
#include "lib/alloc/arena.h"
#include "lib/coords/size.h"

#include <stdbool.h>

#define SCREEN_WIDTH 139
#define SCREEN_HEIGHT 47
#define SCREEN_SIZE                                                                                \
    (Size) {                                                                                       \
        .width = SCREEN_WIDTH, .height = SCREEN_HEIGHT                                             \
    }

typedef void (*ViewCleanupWindowsCallback)(void* view_ptr);
typedef void (*ViewInitWindowsCallback)(void* view_ptr, Arena* arena, Size screen_size);
typedef void (*ViewDrawCallback)(void* view_ptr, Arena* frame);
typedef void (*ViewRefreshCallback)(void* view_ptr, Arena* frame);
typedef void (*ViewHandleInputCallback)(void* view_ptr, Action* action, bool* needs_redraw, int ch);

typedef struct {
    ViewKind screen_kind;
    void* view_ptr;

    ViewCleanupWindowsCallback view_cleanup_windows;
    ViewInitWindowsCallback view_init_windows;
    ViewDrawCallback view_draw;
    ViewRefreshCallback view_refresh;
    ViewHandleInputCallback view_handle_input;
} ParkTuiView;

void parktui_view_init(ParkTuiView* view,
                       ViewKind screen_kind,
                       void* view_ptr,
                       ViewCleanupWindowsCallback view_cleanup_wiandows,
                       ViewInitWindowsCallback view_init_windows,
                       ViewDrawCallback view_draw,
                       ViewRefreshCallback view_refresh,
                       ViewHandleInputCallback view_handle_input);

void parktui_view_draw(Arena* frame, const ParkTuiView* view);

void parktui_view_refresh(Arena* frame, const ParkTuiView* view);

void parktui_view_cleanup(ParkTuiView* view);
