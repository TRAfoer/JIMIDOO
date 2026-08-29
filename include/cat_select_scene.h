#ifndef CAT_SELECT_SCENE_H
#define CAT_SELECT_SCENE_H

#include <stdint.h>

#include "cat_selection.h"

typedef enum CatSelectCommand {
    CAT_SELECT_NONE,
    CAT_SELECT_PREVIOUS,
    CAT_SELECT_NEXT,
    CAT_SELECT_BACK,
    CAT_SELECT_CONFIRM
} CatSelectCommand;

typedef enum CatSelectSceneResult {
    CAT_SELECT_SCENE_UNAVAILABLE,
    CAT_SELECT_SCENE_BACK,
    CAT_SELECT_SCENE_CONFIRM
} CatSelectSceneResult;

CatSelectCommand catSelectCommandForKeys(uint32_t keys_down);
CatSelectCommand catSelectTouchCommandAt(int x, int y);
bool catSelectScenePrepare(CatId cat);
void catSelectSceneDraw(CatId cat, bool redraw_subscreen);
CatSelectSceneResult catSelectSceneRun(CatSelectionSession *session);

#endif
