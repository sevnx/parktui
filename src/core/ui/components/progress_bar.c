#include "progress_bar.h"
#include "lib/ui/text.h"
#include <wchar.h>

#define FILLED_BLOCK L"\u2588"
#define EMPTY_BLOCK L"\u2591"

#define MAX_BAR_WIDTH 120

void progress_bar_init_windows(
  ProgressBar* bar, Arena* arena, uint16_t width, Position position, bool is_centered) {
    bar->is_centered = is_centered;

    const Size label_size = (Size){ .width = width, .height = 1 };
    const Position label_position = position;

    const uint16_t bar_width = (uint16_t)(width - PROGRESS_BAR_VALUE_WIDTH - 1);
    const Size bar_size = (Size){ .width = bar_width, .height = PROGRESS_BAR_HEIGHT };
    const Position bar_position = (Position){ .x = position.x, .y = (uint16_t)(position.y + 1) };

    const Size value_size =
      (Size){ .width = PROGRESS_BAR_VALUE_WIDTH, .height = PROGRESS_BAR_HEIGHT };
    const Position value_position =
      (Position){ .x = (uint16_t)(position.x + bar_width + 1), .y = (uint16_t)(position.y + 1) };

    window_init(&bar->label_window, arena, label_size, label_position, L"", 0, false);
    window_init(&bar->bar_window, arena, bar_size, bar_position, L"", 0, true);
    window_init(&bar->value_window, arena, value_size, value_position, L"", 0, true);
}

void progress_bar_draw(
  ProgressBar* bar, Arena* frame, const wchar_t* label, double value, double min, double max) {
    TextConfig label_config = (TextConfig){ .vertical_alignment = TEXT_VERTICAL_CENTER,
                                            .horizontal_alignment = TEXT_HORIZONTAL_LEFT,
                                            .absolute = { .x = 0, .y = 0 } };
    text_draw(frame, &bar->label_window, &label_config, L"# %ls", label);

    window_draw_border(&bar->bar_window, (BorderConfig){ .color = TERM_COLOR_WHITE });

    uint16_t bar_inner_width = (uint16_t)(bar->bar_window.content_win.size.width);
    if (bar_inner_width > 0) {
        bar_inner_width = (uint16_t)(bar_inner_width - 1);
    }
    if (bar_inner_width > MAX_BAR_WIDTH) {
        bar_inner_width = MAX_BAR_WIDTH;
    }

    wchar_t bar_str[MAX_BAR_WIDTH + 1];
    bar_str[0] = L'\0';

    if (bar->is_centered) {
        double normalized = (value - min) / (max - min);
        uint16_t center = (uint16_t)(bar_inner_width / 2);
        uint16_t value_pos = (uint16_t)(normalized * (double)bar_inner_width);

        for (uint16_t i = 0; i < bar_inner_width; i++) {
            if ((value >= 0 && i >= center && i < value_pos) ||
                (value < 0 && i >= value_pos && i < center)) {
                wcscat(bar_str, FILLED_BLOCK);
            } else {
                wcscat(bar_str, EMPTY_BLOCK);
            }
        }
    } else {
        double normalized = (value - min) / (max - min);
        if (normalized < 0.0)
            normalized = 0.0;
        if (normalized > 1.0)
            normalized = 1.0;

        uint16_t filled_count = (uint16_t)(normalized * (double)bar_inner_width);

        for (uint16_t i = 0; i < bar_inner_width; i++) {
            if (i < filled_count) {
                wcscat(bar_str, FILLED_BLOCK);
            } else {
                wcscat(bar_str, EMPTY_BLOCK);
            }
        }
    }

    TextConfig bar_config = (TextConfig){ .vertical_alignment = TEXT_VERTICAL_CENTER,
                                          .horizontal_alignment = TEXT_HORIZONTAL_LEFT,
                                          .absolute = { .x = 0, .y = 0 } };
    text_draw(frame, &bar->bar_window, &bar_config, L"%ls", bar_str);

    window_draw_border(&bar->value_window, (BorderConfig){ .color = TERM_COLOR_WHITE });

    TextConfig value_config = (TextConfig){ .vertical_alignment = TEXT_VERTICAL_CENTER,
                                            .horizontal_alignment = TEXT_HORIZONTAL_CENTER,
                                            .absolute = { .x = 0, .y = 0 } };
    if (bar->is_centered && value >= 0) {
        text_draw(frame, &bar->value_window, &value_config, L"+%.2f", value);
    } else {
        text_draw(frame, &bar->value_window, &value_config, L"%.2f", value);
    }
}

void progress_bar_cleanup(ProgressBar* bar) {
    window_destroy(&bar->label_window);
    window_destroy(&bar->bar_window);
    window_destroy(&bar->value_window);
}
