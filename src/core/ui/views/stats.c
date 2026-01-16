#include "stats.h"
#include "core/fsm/states.h"
#include "core/ui/view.h"
#include "lib/ui/layout_utils.h"
#include "lib/ui/terminal.h"
#include "lib/ui/text.h"

static const wchar_t* STATS_TITLE[] = {
    L"  /$$$$$$  /$$$$$$$$ /$$$$$$  /$$$$$$$$  /$$$$$$ ",
    L" /$$__  $$|__  $$__//$$__  $$|__  $$__/ /$$__  $$",
    L"| $$  \\__/   | $$  | $$  \\ $$   | $$    | $$  \\__/",
    L"|  $$$$$$    | $$  | $$$$$$$$   | $$    |  $$$$$$ ",
    L" \\____  $$   | $$  | $$__  $$   | $$     \\____  $$",
    L" /$$  \\ $$   | $$  | $$  | $$   | $$     /$$  \\ $$",
    L"|  $$$$$$/   | $$  | $$  | $$   | $$    |  $$$$$$/",
    L" \\______/    |__/  |__/  |__/   |__/     \\______/ ",
};
static const uint16_t STATS_TITLE_LINES = sizeof(STATS_TITLE) / sizeof(STATS_TITLE[0]);

#define STATS_BAR_WIDTH 100
#define STATS_BAR_TOTAL_HEIGHT 4 // 1 for label + 3 for bar with border
#define STATS_BAR_SPACING 1

void stats_view_init_data(StatsView* view, SessionModifiers* modifiers) {
    view->modifiers = modifiers;
}

void stats_view_init_windows(void* view_ptr, Arena* arena, Size size) {
    StatsView* view = (StatsView*)view_ptr;
    Position position = get_centered_position(size, SCREEN_SIZE);

    const uint16_t TOP_PADDING = 3;
    const uint16_t CONTENT_START_X =
      (uint16_t)(position.x + (SCREEN_SIZE.width - STATS_BAR_WIDTH) / 2);

    // Title window
    window_init(&view->title,
                arena,
                (Size){ .width = SCREEN_SIZE.width, .height = STATS_TITLE_LINES },
                (Position){ .x = position.x, .y = (uint16_t)(position.y + TOP_PADDING) },
                L"",
                0,
                false);

    // Calculate starting Y for progress bars (after title)
    uint16_t bars_start_y = (uint16_t)(position.y + TOP_PADDING + STATS_TITLE_LINES + 3);

    // Initialize progress bars
    progress_bar_init_windows(&view->attractivity_bar,
                              arena,
                              STATS_BAR_WIDTH,
                              (Position){ .x = CONTENT_START_X, .y = bars_start_y },
                              false);

    bars_start_y = (uint16_t)(bars_start_y + STATS_BAR_TOTAL_HEIGHT + STATS_BAR_SPACING);
    progress_bar_init_windows(&view->satisfaction_bar,
                              arena,
                              STATS_BAR_WIDTH,
                              (Position){ .x = CONTENT_START_X, .y = bars_start_y },
                              false);

    bars_start_y = (uint16_t)(bars_start_y + STATS_BAR_TOTAL_HEIGHT + STATS_BAR_SPACING);
    progress_bar_init_windows(&view->prestige_bar,
                              arena,
                              STATS_BAR_WIDTH,
                              (Position){ .x = CONTENT_START_X, .y = bars_start_y },
                              false);

    bars_start_y = (uint16_t)(bars_start_y + STATS_BAR_TOTAL_HEIGHT + STATS_BAR_SPACING);
    progress_bar_init_windows(&view->satisfaction_change_bar,
                              arena,
                              STATS_BAR_WIDTH,
                              (Position){ .x = CONTENT_START_X, .y = bars_start_y },
                              true);

    bars_start_y = (uint16_t)(bars_start_y + STATS_BAR_TOTAL_HEIGHT + STATS_BAR_SPACING);
    progress_bar_init_windows(&view->daily_expenses_bar,
                              arena,
                              STATS_BAR_WIDTH,
                              (Position){ .x = CONTENT_START_X, .y = bars_start_y },
                              false);

    bars_start_y = (uint16_t)(bars_start_y + STATS_BAR_TOTAL_HEIGHT + STATS_BAR_SPACING);
    progress_bar_init_windows(&view->frames_to_open_barrier_bar,
                              arena,
                              STATS_BAR_WIDTH,
                              (Position){ .x = CONTENT_START_X, .y = bars_start_y },
                              false);

    // Instructions window at the bottom
    bars_start_y = (uint16_t)(bars_start_y + STATS_BAR_TOTAL_HEIGHT + 2);
    window_init(&view->instructions,
                arena,
                (Size){ .width = SCREEN_SIZE.width, .height = 1 },
                (Position){ .x = position.x, .y = bars_start_y },
                L"",
                0,
                false);
}

void stats_view_draw(void* view_ptr, Arena* frame) {
    StatsView* view = (StatsView*)view_ptr;

    // Draw title
    TextConfig title_config = (TextConfig){ .vertical_alignment = TEXT_VERTICAL_ABSOLUTE,
                                            .horizontal_alignment = TEXT_HORIZONTAL_CENTER,
                                            .absolute = { .x = 0, .y = 0 } };
    for (uint16_t i = 0; i < STATS_TITLE_LINES; i++) {
        title_config.absolute.y = i;
        text_draw(frame, &view->title, &title_config, L"%ls", STATS_TITLE[i]);
    }

    // Draw progress bars
    progress_bar_draw(&view->attractivity_bar,
                      frame,
                      L"Attractivity",
                      view->modifiers->attractiveness,
                      ATTRACTIVENESS_MIN,
                      ATTRACTIVENESS_MAX);

    progress_bar_draw(&view->satisfaction_bar,
                      frame,
                      L"Satisfaction",
                      view->modifiers->satisfaction,
                      SATISFACTION_MIN,
                      SATISFACTION_MAX);

    progress_bar_draw(&view->prestige_bar,
                      frame,
                      L"Prestige",
                      view->modifiers->prestige,
                      PRESTIGE_MIN,
                      PRESTIGE_MAX);

    progress_bar_draw(&view->satisfaction_change_bar,
                      frame,
                      L"Daily Satisfaction Change",
                      view->modifiers->satisfaction_daily_change,
                      SATISFACTION_DAILY_CHANGE_MIN,
                      SATISFACTION_DAILY_CHANGE_MAX);

    progress_bar_draw(&view->daily_expenses_bar,
                      frame,
                      L"Daily Expenses",
                      view->modifiers->daily_expenses,
                      DAILY_EXPENSES_MIN,
                      DAILY_EXPENSES_MAX);

    progress_bar_draw(&view->frames_to_open_barrier_bar,
                      frame,
                      L"Frames to Open Barrier",
                      view->modifiers->frames_to_open_barrier,
                      FRAMES_TO_OPEN_BARRIER_MIN,
                      FRAMES_TO_OPEN_BARRIER_MAX);

    TextConfig instructions_config = (TextConfig){ .vertical_alignment = TEXT_VERTICAL_CENTER,
                                                   .horizontal_alignment = TEXT_HORIZONTAL_CENTER,
                                                   .absolute = { .x = 0, .y = 0 } };
    text_draw(frame, &view->instructions, &instructions_config, L"Press ESC to return");
}

void stats_view_refresh(void* view_ptr, Arena* frame) {
    stats_view_draw(view_ptr, frame);
}

void stats_view_cleanup_windows(void* view_ptr) {
    StatsView* view = (StatsView*)view_ptr;

    window_destroy(&view->title);
    window_destroy(&view->instructions);
    progress_bar_cleanup(&view->attractivity_bar);
    progress_bar_cleanup(&view->satisfaction_bar);
    progress_bar_cleanup(&view->prestige_bar);
    progress_bar_cleanup(&view->satisfaction_change_bar);
}

void stats_view_handle_input(void* view_ptr, Action* action, bool* needs_redraw, int ch) {
    (void)view_ptr;
    (void)needs_redraw;

    switch (ch) {
        case TERM_ESC_KEY:
            action->tag = ACTION_TRANSITION_TO;
            action->data.transition_to.state = STATE_PLAYING;
            break;
        default:
            break;
    }
}
