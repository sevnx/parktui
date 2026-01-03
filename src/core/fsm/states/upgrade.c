#include "upgrade.h"
#include "core/fsm/fsm.h"
#include "core/fsm/states/upgrade.h"
#include "core/ui/ui_handler.h"
#include "core/ui/views/upgrade.h"
#include "lib/error/exit.h"
#include <stdlib.h>

void fsm_state_upgrade_on_enter(FSM* fsm) {
    UpgradeView* upgrade_view = arena_alloc(fsm->arenas->ui, sizeof(UpgradeView));
    if (upgrade_view == NULL) {
        EXIT_WITH_MESSAGE("Failed to allocate upgrade view");
    }

    upgrade_view_init_data(upgrade_view,
                           &fsm->current_session->upgrade_manager.upgrades[0],
                           &fsm->current_session->session_state.modifiers.balance,
                           fsm->current_session->upgrade_manager.upgrade_count);
    ui_push_overlay(fsm->ui, upgrade_view, SCREEN_UPGRADE, fsm->ui->term_size);
}

void fsm_state_upgrade_on_exit(FSM* fsm) {
    ui_pop_overlay(fsm->ui);
    dialog_init_empty(&fsm->dialog_context);
}

void fsm_state_upgrade_on_frame(FSM* fsm, Action* action) {
    (void)fsm;
    (void)action;
}

void fsm_state_upgrade_on_input(FSM* fsm, Action* action, int ch) {
    (void)fsm;
    (void)action;
    (void)ch;
}
