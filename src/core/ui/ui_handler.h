#pragma once

#include "view_stack.h"

typedef struct {
    Arena* ui_arena;
    Arena* frame_arena;
    ViewStack* view_stack;
} UIHandler;

void ui_handler_init(UIHandler* handler, Arena* ui_arena, Arena* frame_arena);

void ui_handler_set_base(UIHandler* handler, void* view_ptr, ViewKind screen_kind);

void ui_handler_push_overlay(UIHandler* handler, void* view_ptr, ViewKind screen_kind);

void ui_handler_draw(UIHandler* handler);

void ui_handler_refresh(UIHandler* handler);

void ui_handler_resize_current(UIHandler* handler, Size size);

void ui_handler_pop_overlay(UIHandler* handler);

ViewKind ui_handler_get_current_screen(UIHandler* handler);

void ui_handler_cleanup(UIHandler* handler);
