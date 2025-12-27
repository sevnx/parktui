#include "map_select.h"
#include "core/ui/view.h"
#include "lib/collection/dynamic_array.h"
#include "lib/ui/layout_utils.h"
#include "lib/ui/text.h"
#include <stdint.h>

static const wchar_t* MAP_SELECT_INSTRUCTIONS =
  L"Select a map with UP/DOWN | press ENTER to start | press ESC to return to the previous screen";

const wchar_t* get_map_select_option_string(void* context, int8_t option) {
    MapArray* maps = (MapArray*)context;
    return DYNAMIC_ARRAY_GET(*maps, option).name;
}

void map_select_view_init_data(MapSelectView* view, MapArray* maps, int8_t* selected_map_index) {
    menu_select_init_data(&view->map_select,
                          selected_map_index,
                          (uint8_t)DYNAMIC_ARRAY_COUNT(*maps),
                          TERM_COLOR_MAGENTA,
                          get_map_select_option_string,
                          maps);
}

void map_select_view_init_windows(void* view_ptr, Arena* arena, Size size) {
    MapSelectView* view = (MapSelectView*)view_ptr;
    Position position = get_centered_position(size, SCREEN_SIZE);

    const uint16_t TOP_PADDING = 5;

    window_init(&view->instructions,
                arena,
                (Size){ .width = SCREEN_SIZE.width, .height = 1 },
                (Position){ .x = position.x, .y = position.y + TOP_PADDING },
                L"",
                0,
                false);

    const uint16_t MAP_SELECT_START_Y = position.y + window_get_bottom_height(&view->instructions);
    const uint16_t MAP_SELECT_HEIGHT =
      SCREEN_SIZE.height - window_get_bottom_height(&view->instructions) / 2;
    menu_select_init_windows(&view->map_select,
                             arena,
                             (Size){ .width = SCREEN_SIZE.width, .height = MAP_SELECT_HEIGHT },
                             (Position){ .x = position.x, .y = MAP_SELECT_START_Y });
}

void map_select_view_draw(void* view_ptr, Arena* frame) {
    MapSelectView* view = (MapSelectView*)view_ptr;

    TextConfig text_config = (TextConfig){ .vertical_alignment = TEXT_VERTICAL_ABSOLUTE,
                                           .horizontal_alignment = TEXT_HORIZONTAL_CENTER,
                                           .absolute = { .x = 0, .y = 0 } };
    text_draw(frame, &view->instructions, &text_config, L"%ls", MAP_SELECT_INSTRUCTIONS);

    menu_select_draw(&view->map_select, frame);
}

void map_select_view_refresh(void* view_ptr, Arena* frame) {
    MapSelectView* view = (MapSelectView*)view_ptr;

    menu_select_refresh(&view->map_select, frame);
}

void map_select_view_cleanup_windows(void* view_ptr) {
    MapSelectView* view = (MapSelectView*)view_ptr;
    window_destroy(&view->instructions);
    menu_select_cleanup(&view->map_select);
}

void map_select_view_handle_input(void* view_ptr, Action* action, bool* needs_redraw, int ch) {
    (void)action;
    MapSelectView* view = (MapSelectView*)view_ptr;

    if (menu_select_handle_input(&view->map_select, ch)) {
        *needs_redraw = true;
    }
}
