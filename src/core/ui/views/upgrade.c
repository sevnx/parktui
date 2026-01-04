#include "upgrade.h"
#include "core/fsm/states.h"
#include "core/ui/view.h"
#include "lib/logger/logger.h"
#include "lib/ui/layout_utils.h"
#include "lib/ui/text.h"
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

static const unsigned int UPGRADE_TITLE_LINES = sizeof(UPGRADE_TITLE) / sizeof(UPGRADE_TITLE[0]);

static const wchar_t* UPGRADE_INSTRUCTIONS =
  L"Move with arrows | press ENTER to buy | press ESC to return to the game";

void upgrade_view_init_data(UpgradeView* view,
                            Upgrade* upgrades,
                            double* balance,
                            size_t upgrade_count) {
    assert(view != NULL);
    assert(upgrades != NULL);
    assert(balance != NULL);

    view->selected_upgrade = 0;
    upgrade_menu_select_init_data(&view->menu,
                                  &view->selected_upgrade,
                                  NB_UPGRADE_SHOWN,
                                  upgrade_count,
                                  TERM_COLOR_MAGENTA,
                                  upgrades);

    view->balance = balance;
}

void upgrade_view_init_windows(void* view_ptr, Arena* arena, Size size) {
    assert(view_ptr != NULL);
    assert(arena != NULL);

    UpgradeView* view = (UpgradeView*)view_ptr;

    uint16_t y = 1;
    uint16_t terminal_width = size.width;

    window_init(&view->title,
                arena,
                (Size){ .width = terminal_width, .height = UPGRADE_TITLE_LINES },
                (Position){ .x = 0, .y = y },
                L"",
                0,
                false);

    y += UPGRADE_TITLE_LINES + 3;

    window_init(&view->money,
                arena,
                (Size){ .width = terminal_width, .height = 1 },
                (Position){ .x = 0, .y = y++ },
                L"",
                0,
                false);

    uint16_t instructions_y = size.height - 1;
    window_init(&view->instructions,
                arena,
                (Size){ .width = terminal_width, .height = 1 },
                (Position){ .x = 0, .y = instructions_y },
                L"",
                0,
                false);

    uint16_t available_height = instructions_y - y;

    uint16_t menu_height = available_height - 1;
    uint16_t vertical_space = available_height - menu_height - 1;
    uint16_t menu_y = y + (vertical_space / 2);

    upgrade_menu_select_init_windows(&view->menu,
                                     arena,
                                     (Size){ .width = terminal_width, .height = menu_height },
                                     (Position){ .x = 0, .y = menu_y });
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
    text_draw(frame, &view->money, &text_config, L"Balance : %.2f$", *view->balance);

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
        default:
            if (upgrade_menu_select_handle_input(&view->menu, ch)) {
                *needs_redraw = true;
            }
            LOG_INFO("Selected option: %d", view->selected_upgrade);
            break;
    }
}
