#include <assert.h>
#include <stdint.h>
#include <nds.h>

#include "debug_scene.h"

int main(void)
{
    DebugSceneState state;
    DebugBattleSelection resolved;
    BattleRng rng;

    assert(debugTitleLaunchForKeys(KEY_START, KEY_START | KEY_L) ==
           DEBUG_TITLE_LAUNCH_MENU);
    assert(debugTitleLaunchForKeys(KEY_START, KEY_START) ==
           DEBUG_TITLE_LAUNCH_QUICK_BATTLE);
    debugSceneStateInit(&state, 37u);
    assert(state.player_status == 37u);
    assert(state.crisis == 1u && state.row == DEBUG_ROW_PLAYER_STATUS);
    debugSceneApplyCommand(&state, DEBUG_COMMAND_PLUS_10);
    assert(state.player_status == 47u);
    debugSceneApplyCommand(&state, DEBUG_COMMAND_ROW_NEXT);
    assert(state.row == DEBUG_ROW_CRISIS);
    debugSceneApplyCommand(&state, DEBUG_COMMAND_PLUS_10);
    assert(state.crisis == 11u);
    debugSceneApplyCommand(&state, DEBUG_COMMAND_MINUS_10);
    assert(state.crisis == 1u);
    debugSceneApplyCommand(&state, DEBUG_COMMAND_ROW_NEXT);
    assert(state.row == DEBUG_ROW_PLAYER);
    debugSceneApplyCommand(&state, DEBUG_COMMAND_PLUS_10);
    assert(catSelectorChoice(&state.player_selector) == CAT_CHOICE_ORANGE);
    debugSceneApplyCommand(&state, DEBUG_COMMAND_NEXT);
    assert(catSelectorChoice(&state.player_selector) == CAT_CHOICE_TABBY);
    debugSceneApplyCommand(&state, DEBUG_COMMAND_ROW_NEXT);
    assert(state.row == DEBUG_ROW_ENEMY);
    debugSceneApplyCommand(&state, DEBUG_COMMAND_PREVIOUS);
    debugSceneApplyCommand(&state, DEBUG_COMMAND_PREVIOUS);
    assert(catSelectorChoice(&state.enemy_selector) == CAT_CHOICE_RANDOM);

    debugSceneApplyTouch(&state, 20, 16);
    assert(state.row == DEBUG_ROW_PLAYER_STATUS);
    debugSceneApplyTouch(&state, 20, 48);
    assert(state.row == DEBUG_ROW_CRISIS);
    debugSceneApplyTouch(&state, 128, 80);
    assert(state.row == DEBUG_ROW_PLAYER);
    debugSceneApplyTouch(&state, 128, 112);
    assert(state.row == DEBUG_ROW_ENEMY);

    state.player_status = 250u;
    state.row = DEBUG_ROW_PLAYER_STATUS;
    debugSceneApplyCommand(&state, DEBUG_COMMAND_PLUS_10);
    assert(state.player_status == 255u);
    debugSceneApplyCommand(&state, DEBUG_COMMAND_NEXT);
    assert(state.player_status == 255u);
    state.player_status = 3u;
    debugSceneApplyCommand(&state, DEBUG_COMMAND_MINUS_10);
    assert(state.player_status == 0u);
    state.crisis = 15u;
    assert(debugSceneRewardCount(&state) == 16u);

    battleRngSeed(&rng, 123u);
    assert(debugSceneResolve(&state, &rng, &resolved));
    assert(resolved.player_status == 0u);
    assert(resolved.crisis == 15u);
    assert((unsigned int)resolved.player_cat < CAT_COUNT);
    assert((unsigned int)resolved.enemy_cat < CAT_COUNT);
    assert(catSelectorChoice(&state.enemy_selector) == CAT_CHOICE_RANDOM);
    return 0;
}
