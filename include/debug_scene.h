#ifndef DEBUG_SCENE_H
#define DEBUG_SCENE_H

#include <stdbool.h>
#include <stdint.h>

#include "battle_rng.h"
#include "cat_selector.h"
#include "progression.h"

enum {
    DEBUG_NUMERIC_LEFT_X = 170,
    DEBUG_NUMERIC_VALUE_X = 198,
    DEBUG_NUMERIC_RIGHT_X = 236,
    DEBUG_NUMERIC_LEFT_TOUCH_MIN = 160,
    DEBUG_NUMERIC_LEFT_TOUCH_MAX = 192,
    DEBUG_NUMERIC_RIGHT_TOUCH_MIN = 224
};

typedef enum DebugSceneRow {
    DEBUG_ROW_PLAYER_STATUS,
    DEBUG_ROW_CRISIS,
    DEBUG_ROW_PLAYER,
    DEBUG_ROW_ENEMY,
    DEBUG_ROW_COUNT
} DebugSceneRow;

typedef enum DebugSceneCommand {
    DEBUG_COMMAND_NONE,
    DEBUG_COMMAND_ROW_PREVIOUS,
    DEBUG_COMMAND_ROW_NEXT,
    DEBUG_COMMAND_PREVIOUS,
    DEBUG_COMMAND_NEXT,
    DEBUG_COMMAND_MINUS_10,
    DEBUG_COMMAND_PLUS_10,
    DEBUG_COMMAND_BACK,
    DEBUG_COMMAND_START
} DebugSceneCommand;

typedef struct DebugSceneState {
    uint8_t player_status;
    uint8_t crisis;
    DebugSceneRow row;
    ChoiceSelector player_selector;
    ChoiceSelector enemy_selector;
} DebugSceneState;

typedef struct DebugBattleSelection {
    uint8_t player_status;
    uint8_t crisis;
    CatId player_cat;
    CatId enemy_cat;
} DebugBattleSelection;

typedef enum DebugSceneResult {
    DEBUG_SCENE_UNAVAILABLE,
    DEBUG_SCENE_BACK,
    DEBUG_SCENE_START
} DebugSceneResult;

typedef enum DebugTitleLaunch {
    DEBUG_TITLE_LAUNCH_NONE,
    DEBUG_TITLE_LAUNCH_QUICK_BATTLE,
    DEBUG_TITLE_LAUNCH_MENU
} DebugTitleLaunch;

bool debugSceneEntryRequested(uint32_t keys_down, uint32_t keys_held);
DebugTitleLaunch debugTitleLaunchForKeys(uint32_t keys_down,
                                        uint32_t keys_held);
void debugSceneStateInit(DebugSceneState *state, uint8_t formal_status);
DebugSceneCommand debugSceneKeyCommand(uint32_t keys_down);
void debugSceneApplyCommand(DebugSceneState *state, DebugSceneCommand command);
void debugSceneApplyTouch(DebugSceneState *state, int x, int y);
bool debugSceneResolve(const DebugSceneState *state, BattleRng *rng,
                       DebugBattleSelection *selection);
uint16_t debugSceneRewardCount(const DebugSceneState *state);
bool debugScenePrepare(const DebugSceneState *state);
void debugSceneDraw(const DebugSceneState *state, bool redraw_subscreen);
DebugSceneResult debugSceneRun(DebugSceneState *state, BattleRng *rng,
                               DebugBattleSelection *selection);

#endif
