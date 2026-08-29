#include <assert.h>
#include <stdint.h>
#include <nds.h>
#include "debug_scene.h"

int main(void)
{
    DebugSceneState state;
    DebugBattleSelection resolved;
    BattleRng rng;
    assert(debugTitleLaunchForKeys(KEY_START, KEY_START | KEY_L) == DEBUG_TITLE_LAUNCH_MENU);
    assert(debugTitleLaunchForKeys(KEY_START, KEY_START) == DEBUG_TITLE_LAUNCH_QUICK_BATTLE);
    debugSceneStateInit(&state);
    assert(state.crisis == 1u && state.row == DEBUG_ROW_CRISIS);
    assert(debugSceneKeyCommand(KEY_DOWN) == DEBUG_COMMAND_ROW_NEXT);
    assert(debugSceneKeyCommand(KEY_UP) == DEBUG_COMMAND_ROW_PREVIOUS);
    assert(debugSceneKeyCommand(KEY_LEFT) == DEBUG_COMMAND_PREVIOUS);
    assert(debugSceneKeyCommand(KEY_RIGHT) == DEBUG_COMMAND_NEXT);
    assert(debugSceneKeyCommand(KEY_L) == DEBUG_COMMAND_MINUS_10);
    assert(debugSceneKeyCommand(KEY_R) == DEBUG_COMMAND_PLUS_10);
    debugSceneApplyCommand(&state, DEBUG_COMMAND_ROW_NEXT);
    assert(state.row == DEBUG_ROW_PLAYER);
    debugSceneApplyCommand(&state, DEBUG_COMMAND_NEXT);
    assert(catSelectorChoice(&state.player_selector) == CAT_CHOICE_TABBY);
    debugSceneApplyCommand(&state, DEBUG_COMMAND_ROW_NEXT);
    assert(state.row == DEBUG_ROW_ENEMY);
    debugSceneApplyCommand(&state, DEBUG_COMMAND_PREVIOUS);
    debugSceneApplyCommand(&state, DEBUG_COMMAND_PREVIOUS);
    assert(catSelectorChoice(&state.enemy_selector) == CAT_CHOICE_RANDOM);
    debugSceneApplyTouch(&state, 20, 20);
    assert(state.row == DEBUG_ROW_CRISIS && state.crisis == 1u);
    state.row = DEBUG_ROW_PLAYER;
    debugSceneApplyTouch(&state, 67, 60);
    assert(catSelectorChoice(&state.player_selector) == CAT_CHOICE_ORANGE);
    debugSceneApplyTouch(&state, 188, 60);
    assert(catSelectorChoice(&state.player_selector) == CAT_CHOICE_TABBY);
    state.row = DEBUG_ROW_CRISIS;
    debugSceneApplyCommand(&state, DEBUG_COMMAND_PLUS_10);
    assert(state.crisis == 11u);
    debugSceneApplyCommand(&state, DEBUG_COMMAND_MINUS_10);
    assert(state.crisis == 1u);
    battleRngSeed(&rng, 123u);
    assert(debugSceneResolve(&state, &rng, &resolved));
    assert(resolved.crisis == 1u);
    assert(resolved.player_cat == CAT_TABBY);
    assert((unsigned int)resolved.enemy_cat < CAT_COUNT);
    assert(catSelectorChoice(&state.enemy_selector) == CAT_CHOICE_RANDOM);
    return 0;
}
