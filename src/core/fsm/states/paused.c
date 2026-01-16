#include "paused.h"
#include "core/fsm/fsm.h"
#include "core/fsm/states/paused.h"
#include "core/ui/ui_handler.h"
#include "core/ui/views/dialog.h"
#include "core/ui/views/pause.h"
#include "core/ui/views/stats.h"
#include "core/ui/views/upgrade.h"
#include "lib/error/exit.h"
#include <stdlib.h>

void fsm_state_paused_on_enter(FSM* fsm, StateEnterPayload* payload) {
    switch (payload->paused.pause.kind) {
        case OVERLAY_PAUSE: {
            PauseView* pause_view = arena_alloc(fsm->arenas->ui, sizeof(PauseView));
            if (pause_view == NULL) {
                EXIT_WITH_MESSAGE("Failed to allocate pause view");
            }
            pause_view_init_data(pause_view, &fsm->current_session->session_state.modifiers.status);
            ui_push_overlay(fsm->ui, pause_view, SCREEN_PAUSE, fsm->ui->term_size);
            break;
        }
        case OVERLAY_UPGRADE: {
            UpgradeView* upgrade_view = arena_alloc(fsm->arenas->ui, sizeof(UpgradeView));
            if (upgrade_view == NULL) {
                EXIT_WITH_MESSAGE("Failed to allocate upgrade view");
            }
            upgrade_view_init_data(upgrade_view,
                                   &fsm->current_session->upgrade_manager.upgrades[0],
                                   fsm->current_session->upgrade_manager.upgrade_count,
                                   &fsm->current_session->session_state.modifiers.balance);
            ui_push_overlay(fsm->ui, upgrade_view, SCREEN_UPGRADE, fsm->ui->term_size);
            break;
        }
        case OVERLAY_DIALOG: {
            DialogView* dialog_view = arena_alloc(fsm->arenas->ui, sizeof(DialogView));
            if (dialog_view == NULL) {
                EXIT_WITH_MESSAGE("Failed to allocate dialog view");
            }
            DialogContext* dialog_context =
              arena_alloc(fsm->arenas->fsm_state, sizeof(DialogContext));
            if (dialog_context == NULL) {
                EXIT_WITH_MESSAGE("Failed to allocate dialog context");
            }
            *dialog_context = payload->paused.pause.data.dialog.dialog;
            dialog_view_init_data(
              dialog_view, fsm, &fsm->current_session->session_state, dialog_context);
            ui_push_overlay(fsm->ui, dialog_view, SCREEN_DIALOG, fsm->ui->term_size);
            break;
        }
        case OVERLAY_STATS: {
            StatsView* stats_view = arena_alloc(fsm->arenas->ui, sizeof(StatsView));
            if (stats_view == NULL) {
                EXIT_WITH_MESSAGE("Failed to allocate stats view");
            }
            stats_view_init_data(stats_view, &fsm->current_session->session_state.modifiers);
            ui_push_overlay(fsm->ui, stats_view, SCREEN_STATS, fsm->ui->term_size);
            break;
        }
    }
}

void fsm_state_paused_on_exit(FSM* fsm) {
    ui_pop_overlay(fsm->ui);
}

void fsm_state_paused_on_frame(FSM* fsm, Action* action) {
    (void)fsm;
    (void)action;
}

void fsm_state_paused_on_input(FSM* fsm, Action* action, int ch) {
    (void)fsm;
    (void)action;
    (void)ch;
}
