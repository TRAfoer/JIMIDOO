#ifndef PREBATTLE_SCENE_H
#define PREBATTLE_SCENE_H

#include <stdint.h>

#include "cat_selection.h"

typedef enum PrebattleCommand {
    PREBATTLE_NONE,
    PREBATTLE_BACK,
    PREBATTLE_START
} PrebattleCommand;

typedef enum PrebattleSceneResult {
    PREBATTLE_SCENE_UNAVAILABLE,
    PREBATTLE_SCENE_BACK,
    PREBATTLE_SCENE_START
} PrebattleSceneResult;

PrebattleCommand prebattleCommandForKeys(uint32_t keys_down);
PrebattleCommand prebattleTouchCommandAt(int x, int y);
bool prebattleScenePrepare(const CatSelectionSession *session);
void prebattleSceneDraw(const CatSelectionSession *session, uint8_t crisis,
                        bool redraw_subscreen);
PrebattleSceneResult prebattleSceneRun(const CatSelectionSession *session,
                                       uint8_t crisis);

#endif
