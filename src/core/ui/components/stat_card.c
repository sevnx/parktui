#include "stat_card.h"
#include "lib/ui/text.h"

void stat_card_init_windows(StatCard* stat_card, Arena* arena, Size size, Position position) {
    const uint16_t STAT_CARD_HEIGHT = 3;
    const uint16_t STAT_CARD_PADDING_BETWEEN_LABEL_AND_VALUE = 1;

    const uint16_t label_width = (uint16_t)(size.width * 3) / 4;
    const uint16_t value_width = (uint16_t)(size.width * 1) / 4;

    const Size label_size = (Size){ .width = label_width, .height = STAT_CARD_HEIGHT };
    const Size value_size = (Size){ .width = value_width, .height = STAT_CARD_HEIGHT };

    const Position label_position = (Position){ .x = position.x, .y = position.y };
    const Position value_position = (Position){
        .x = (uint16_t)(position.x + label_width + STAT_CARD_PADDING_BETWEEN_LABEL_AND_VALUE),
        .y = position.y
    };

    window_init(&stat_card->label_window, arena, label_size, label_position, L"", 0, true);
    window_init(&stat_card->value_window, arena, value_size, value_position, L"", 0, true);
}

void stat_card_draw(StatCard* stat_card, Arena* frame, const wchar_t* label, const wchar_t* value) {
    window_draw_border(&stat_card->label_window, (BorderConfig){ .color = TERM_COLOR_WHITE });
    window_draw_border(&stat_card->value_window, (BorderConfig){ .color = TERM_COLOR_WHITE });

    TextConfig label_config = (TextConfig){ .vertical_alignment = TEXT_VERTICAL_CENTER,
                                            .horizontal_alignment = TEXT_HORIZONTAL_CENTER,
                                            .absolute = { .x = 0, .y = 0 } };
    text_draw(frame, &stat_card->label_window, &label_config, L"%ls", label);

    TextConfig value_config = (TextConfig){ .vertical_alignment = TEXT_VERTICAL_CENTER,
                                            .horizontal_alignment = TEXT_HORIZONTAL_CENTER,
                                            .absolute = { .x = 0, .y = 0 } };
    text_draw(frame, &stat_card->value_window, &value_config, L"%ls", value);
}

void stat_card_cleanup(StatCard* stat_card) {
    window_destroy(&stat_card->label_window);
    window_destroy(&stat_card->value_window);
}
