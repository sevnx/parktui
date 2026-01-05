#include "upgrade.h"
#include "core/fsm/fsm.h"
#include "core/fsm/states.h"
#include "lib/coords/position.h"
#include "lib/error/unwrap.h"
#include "lib/ui/layout_utils.h"
#include "lib/ui/text.h"
#include "lib/ui/window.h"
#include <assert.h>
#include <string.h>

static const wchar_t* UPGRADE_TITLE[] = {
    L" /$$   /$$ /$$$$$$$   /$$$$$$  /$$$$$$$   /$$$$$$  /$$$$$$$  /$$$$$$$$",
    L"| $$  | $$| $$__  $$ /$$__  $$| $$__  $$ /$$__  $$| $$__  $$| $$_____/",
    L"| $$  | $$| $$  \\ $$| $$  \\__/| $$  \\ $$| $$  \\ $$| $$  \\ $$| $$      ",
    L"| $$  | $$| $$$$$$$/| $$ /$$$$| $$$$$$$/| $$$$$$$$| $$  | $$| $$$$$   ",
    L"| $$  | $$| $$____/ | $$|_  $$| $$__  $$| $$__  $$| $$  | $$| $$__/   ",
    L"| $$  | $$| $$      | $$  \\ $$| $$  \\ $$| $$  | $$| $$  | $$| $$      ",
    L"|  $$$$$$/| $$      |  $$$$$$/| $$  | $$| $$  | $$| $$$$$$$/| $$$$$$$$",
    L" \\______/ |__/       \\______/ |__/  |__/|__/  |__/|_______/ |________/",
};

static const uint8_t UPGRADE_TITLE_LINES = sizeof(UPGRADE_TITLE) / sizeof(UPGRADE_TITLE[0]);

static const wchar_t* UPGRADE_INSTRUCTIONS =
  L"Move with arrows | press ENTER to buy | press ESC to return to the game";

void upgrade_view_init_data(
  UpgradeView* view, FSM* fsm, Upgrade* upgrades, uint8_t upgrade_count, double* balance) {
    assert(view != NULL);
    assert(upgrades != NULL);
    assert(balance != NULL);

    upgrade_menu_select_init_data(
      &view->menu, &view->selected_upgrade, TERM_COLOR_MAGENTA, upgrades, upgrade_count, balance);
    view->fsm = fsm;

    view->balance = balance;
    view->upgrades = upgrades;
}

void upgrade_view_init_windows(void* view_ptr, Arena* arena, Size size) {
    assert(view_ptr != NULL);
    assert(arena != NULL);

    UpgradeView* view = (UpgradeView*)view_ptr;

    Position position = get_centered_position(size, SCREEN_SIZE);
    uint16_t current_y = position.y;

    window_init(&view->title,
                arena,
                (Size){ .width = SCREEN_SIZE.width, .height = UPGRADE_TITLE_LINES },
                (Position){ .x = position.x, .y = current_y },
                L"",
                0,
                false);
    current_y += (uint16_t)(UPGRADE_TITLE_LINES + 2);

    const uint16_t MONEY_BOTTOM_PADDING = 2;
    window_init(&view->money,
                arena,
                (Size){ .width = SCREEN_SIZE.width, .height = 1 },
                (Position){ .x = position.x, .y = current_y },
                L"",
                0,
                false);
    current_y += (uint16_t)(view->money.content_win.size.height + MONEY_BOTTOM_PADDING);

    window_init(&view->instructions,
                arena,
                (Size){ .width = SCREEN_SIZE.width, .height = 1 },
                (Position){ .x = position.x, .y = (uint16_t)(position.y + SCREEN_SIZE.height - 1) },
                L"",
                0,
                false);

    const uint16_t INSTRUCTIONS_TOP_PADDING = 2;

    uint16_t available_height =
      (uint16_t)(view->instructions.outer_win.position.y - current_y - INSTRUCTIONS_TOP_PADDING);

    upgrade_menu_select_init_windows(
      &view->menu,
      arena,
      (Size){ .width = SCREEN_SIZE.width, .height = available_height },
      (Position){ .x = position.x, .y = current_y });
}

void upgrade_view_draw(void* view_ptr, Arena* frame) {
    assert(view_ptr);
    assert(frame);

    UpgradeView* view = view_ptr;

    TextConfig title_text_config = (TextConfig){ .vertical_alignment = TEXT_VERTICAL_ABSOLUTE,
                                                 .horizontal_alignment = TEXT_HORIZONTAL_CENTER,
                                                 .absolute = { .x = 0, .y = 0 } };
    for (uint16_t i = 0; i < UPGRADE_TITLE_LINES; i++) {
        title_text_config.absolute.y = i;
        text_draw(frame, &view->title, &title_text_config, L"%ls", UPGRADE_TITLE[i]);
    }

    TextConfig text_config = (TextConfig){ .vertical_alignment = TEXT_VERTICAL_ABSOLUTE,
                                           .horizontal_alignment = TEXT_HORIZONTAL_CENTER,
                                           .absolute = { .x = 0, .y = 0 } };

    UNWRAP_RESULT(werase(view->money.content_win.win));
    text_draw(frame, &view->money, &text_config, L"Balance : %.2f$", *view->balance);
    UNWRAP_RESULT(wnoutrefresh(view->money.content_win.win));

    upgrade_menu_select_draw(&view->menu, frame);

    text_draw(frame, &view->instructions, &text_config, L"%ls", UPGRADE_INSTRUCTIONS);
}

void upgrade_view_refresh(void* view_ptr, Arena* frame) {
    assert(view_ptr != NULL);
    assert(frame != NULL);

    UpgradeView* view = (UpgradeView*)view_ptr;
    upgrade_menu_select_refresh(&view->menu, frame);
}

void upgrade_view_cleanup_windows(void* view_ptr) {
    assert(view_ptr != NULL);

    UpgradeView* view = (UpgradeView*)view_ptr;

    window_destroy(&view->title);
    window_destroy(&view->money);
    window_destroy(&view->instructions);
    upgrade_menu_select_cleanup(&view->menu);
}

void upgrade_view_handle_input(void* view_ptr, Action* action, bool* needs_redraw, int ch) {
    UpgradeView* view = (UpgradeView*)view_ptr;
    switch (ch) {
        case TERM_ESC_KEY:
            action->tag = ACTION_TRANSITION_TO;
            action->data.transition_to.state = STATE_PLAYING;
            action->data.transition_to.payload.playing.unused = 0;
            break;
        case '\n':
            FSM* fsm = view->fsm;
            Session* session = fsm->current_session;
            Upgrade* selected_upgrade = &view->upgrades[view->selected_upgrade];
            if (session->session_state.modifiers.balance < selected_upgrade->description->price) {
                break;
            }
            if (selected_upgrade->current_level >= selected_upgrade->description->max_level) {
                break;
            }
            session->session_state.modifiers.balance -= selected_upgrade->description->price;
            session_state_apply_modifiers(&session->session_state,
                                          &selected_upgrade->description->modifiers);
            selected_upgrade->current_level++;
            action->tag = ACTION_RELOAD_CURRENT;
            break;
        default:
            if (upgrade_menu_select_handle_input(&view->menu, ch)) {
                *needs_redraw = true;
            }
            break;
    }
}
