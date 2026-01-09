#include "game_over.h"

#include "core/ui/view.h"
#include "lib/ncurses/ncurses_portable.h"
#include "lib/ui/layout_utils.h"
#include "lib/ui/text.h"
#include <wchar.h>

static const wchar_t* VICTORY_TITLE[] = {
    L"$$\\    $$\\ $$$$$$\\  $$$$$$\\ $$$$$$$$\\  $$$$$$\\  $$$$$$$\\ $$\\     $$\\ ",
    L"$$ |   $$ |\\_$$  _|$$  __$$\\\\__$$  __|$$  __$$\\ $$  __$$\\\\$$\\   $$  |",
    L"$$ |   $$ |  $$ |  $$ /  \\__|  $$ |   $$ /  $$ |$$ |  $$ |\\$$\\ $$  / ",
    L"\\$$\\  $$  |  $$ |  $$ |        $$ |   $$ |  $$ |$$$$$$$  | \\$$$$  /  ",
    L" \\$$\\$$  /   $$ |  $$ |        $$ |   $$ |  $$ |$$  __$$<   \\$$  /   ",
    L"  \\$$$  /    $$ |  $$ |  $$\\   $$ |   $$ |  $$ |$$ |  $$ |   $$ |    ",
    L"   \\$  /   $$$$$$\\ \\$$$$$$  |  $$ |    $$$$$$  |$$ |  $$ |   $$ |    ",
    L"    \\_/    \\______| \\______/   \\__|    \\______/ \\__|  \\__|   \\__|    ",
};

static const wchar_t* DEFEAT_TITLE[] = {
    L"$$$$$$$\\  $$$$$$$$\\ $$$$$$$$\\ $$$$$$$$\\  $$$$$$\\ $$$$$$$$\\ ",
    L"$$  __$$\\ $$  _____|$$  _____|$$  _____|$$  __$$\\\\__$$  __|",
    L"$$ |  $$ |$$ |      $$ |      $$ |      $$ /  $$ |  $$ |   ",
    L"$$ |  $$ |$$$$$\\    $$$$$\\    $$$$$\\    $$$$$$$$ |  $$ |   ",
    L"$$ |  $$ |$$  __|   $$  __|   $$  __|   $$  __$$ |  $$ |   ",
    L"$$ |  $$ |$$ |      $$ |      $$ |      $$ |  $$ |  $$ |   ",
    L"$$$$$$$  |$$$$$$$$\\ $$ |      $$$$$$$$\\ $$ |  $$ |  $$ |   ",
    L"\\_______/ \\________|\\__|      \\________|\\__|  \\__|  \\__|   ",
};

static const wchar_t* STAT_CARD_LABELS[STAT_CARD_KIND_COUNT] = {
    L"Days survived",
    L"Total money earned",
    L"Total cars served",
};

void get_stat_card_value(wchar_t* value,
                         StatCardKind kind,
                         SessionState* session_state,
                         size_t max_length) {
    switch (kind) {
        case STAT_CARD_KIND_DAYS:
            swprintf(value, max_length, L"%d", session_state->time.days + 1);
            break;
        case STAT_CARD_KIND_MONEY:
            uint32_t total_money_earned = (uint32_t)session_state->statistics.total_money_earned;
            swprintf(value, max_length, L"$%u", total_money_earned);
            break;
        case STAT_CARD_KIND_CARS:
            swprintf(value, max_length, L"%u", session_state->statistics.total_cars_entered);
            break;
    }
}

// Both have the same number of lines
const uint16_t title_lines = sizeof(VICTORY_TITLE) / sizeof(VICTORY_TITLE[0]);

const wchar_t** get_game_over_title(SessionStatus status) {
    return status == SESSION_STATUS_WON ? VICTORY_TITLE : DEFEAT_TITLE;
}

static const wchar_t* FOOTER_TEXT = L"Press any key to return to MENU";

void game_over_view_init_data(GameOverView* view,
                              SessionState* session_state,
                              SessionStatus status) {
    view->session_state = session_state;
    view->status = status;
}

void game_over_view_init_windows(void* view_ptr, Arena* arena, Size size) {
    GameOverView* view = (GameOverView*)view_ptr;
    Position position = get_centered_position(size, SCREEN_SIZE);

    const uint16_t TOP_PADDING = 3;
    const uint16_t FOOTER_HEIGHT = 3;

    window_init(&view->title,
                arena,
                (Size){ .width = SCREEN_SIZE.width, .height = title_lines },
                (Position){ .x = position.x, .y = position.y + TOP_PADDING },
                L"",
                0,
                false);

    uint16_t title_bottom = window_get_bottom_height(&view->title);
    uint16_t footer_top = (uint16_t)(position.y + SCREEN_SIZE.height - FOOTER_HEIGHT);
    uint16_t stats_area_height = (uint16_t)(footer_top - title_bottom - 2);
    uint16_t stat_card_height = 3;
    uint16_t total_stats_height = (uint16_t)(stat_card_height * 3 + 2);
    uint16_t stats_start_y =
      (uint16_t)(title_bottom + 1 + (stats_area_height - total_stats_height) / 2);

    for (uint16_t i = 0; i < STAT_CARD_KIND_COUNT; i++) {
        stat_card_init_windows(
          &view->stat_cards[i],
          arena,
          (Size){ .width = SCREEN_SIZE.width, .height = stat_card_height },
          (Position){ .x = position.x, .y = (uint16_t)(stats_start_y + i * stat_card_height) });
    }

    window_init(&view->footer,
                arena,
                (Size){ .width = SCREEN_SIZE.width, .height = FOOTER_HEIGHT },
                (Position){ .x = position.x, .y = footer_top },
                L"",
                0,
                true);
}

void game_over_view_draw(void* view_ptr, Arena* frame) {
    GameOverView* view = (GameOverView*)view_ptr;

    const wchar_t** title_text = get_game_over_title(view->session_state->modifiers.status);

    TextConfig title_text_config = (TextConfig){ .vertical_alignment = TEXT_VERTICAL_ABSOLUTE,
                                                 .horizontal_alignment = TEXT_HORIZONTAL_CENTER,
                                                 .absolute = { .x = 0, .y = 0 } };
    for (uint16_t i = 0; i < title_lines; i++) {
        title_text_config.absolute.y = i;
        text_draw(frame, &view->title, &title_text_config, L"%ls", title_text[i]);
    }

    for (uint16_t i = 0; i < STAT_CARD_KIND_COUNT; i++) {
        const size_t width = view->stat_cards->value_window.content_win.size.width;
        wchar_t* value = arena_alloc(frame, width * sizeof(wchar_t));
        get_stat_card_value(value, (StatCardKind)i, view->session_state, sizeof(value));
        stat_card_draw(&view->stat_cards[i], frame, STAT_CARD_LABELS[i], value);
    }

    // Draw footer
    window_draw_border(&view->footer, (BorderConfig){ .color = TERM_COLOR_WHITE });
    TextConfig footer_text_config = (TextConfig){ .vertical_alignment = TEXT_VERTICAL_CENTER,
                                                  .horizontal_alignment = TEXT_HORIZONTAL_CENTER,
                                                  .absolute = { .x = 0, .y = 0 } };
    text_draw(frame, &view->footer, &footer_text_config, L"%ls", FOOTER_TEXT);
}

void game_over_view_refresh(void* view_ptr, Arena* frame) {
    (void)view_ptr;
    (void)frame;
}

void game_over_view_cleanup_windows(void* view_ptr) {
    GameOverView* view = (GameOverView*)view_ptr;
    window_destroy(&view->title);
    window_destroy(&view->footer);
}

void game_over_view_handle_input(void* view_ptr, Action* action, bool* needs_redraw, int ch) {
    (void)view_ptr;
    (void)needs_redraw;
    (void)action;
    (void)ch;
}
