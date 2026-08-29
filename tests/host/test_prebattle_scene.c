#include <assert.h>
#include <nds.h>
#include "prebattle_scene.h"

int main(void)
{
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
    return 0;
}
