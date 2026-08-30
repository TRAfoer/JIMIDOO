#include <assert.h>
#include <nds.h>
#include "prebattle_scene.h"

static unsigned int preload_calls;
static PrebattleViewMode preloaded_mode;

static bool preloadView(const PrebattleContext *context,
                        PrebattleViewMode mode)
{
    assert(context != NULL);
    ++preload_calls;
    preloaded_mode = mode;
    return mode != PREBATTLE_VIEW_ENEMY_GROWTH;
}

int main(void)
{
    PrebattleContext context = {0};

    assert(prebattleCommandForKeys(KEY_A) == PREBATTLE_START);
    assert(prebattleCommandForKeys(KEY_B) == PREBATTLE_BACK);
    assert(prebattleTouchCommandAt(64, 165) == PREBATTLE_BACK);
    assert(prebattleTouchCommandAt(192, 165) == PREBATTLE_START);
    assert(prebattleTouchCommandAt(100, 80) == PREBATTLE_NONE);
    assert(prebattleViewModeForInput(KEY_L, false, 0, 0) ==
           PREBATTLE_VIEW_PLAYER_BUFFS);
    assert(prebattleViewModeForInput(KEY_R, false, 0, 0) ==
           PREBATTLE_VIEW_ENEMY_GROWTH);
    assert(prebattleViewModeForInput(0u, false, 0, 0) ==
           PREBATTLE_VIEW_OVERVIEW);
    assert(prebattleViewModeForInput(0u, true, 32, 24) ==
           PREBATTLE_VIEW_PLAYER_BUFFS);
    assert(prebattleViewModeForInput(0u, true, 224, 24) ==
           PREBATTLE_VIEW_ENEMY_GROWTH);
    assert(prebattleViewModeForInput(0u, true, 128, 80) ==
           PREBATTLE_VIEW_OVERVIEW);
    prebattleSceneSetPagePreloader(preloadView);
    assert(prebattleScenePreloadView(&context,
                                     PREBATTLE_VIEW_PLAYER_BUFFS));
    assert(preload_calls == 1u);
    assert(preloaded_mode == PREBATTLE_VIEW_PLAYER_BUFFS);
    assert(!prebattleScenePreloadView(&context,
                                      PREBATTLE_VIEW_ENEMY_GROWTH));
    assert(preload_calls == 2u);
    prebattleSceneSetPagePreloader(NULL);
    assert(prebattleScenePreloadView(&context, PREBATTLE_VIEW_OVERVIEW));
    return 0;
}
