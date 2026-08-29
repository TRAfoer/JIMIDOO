#include "cat_select_scene.h"
#include <nds.h>
#include "choice_selector_view.h"

CatSelectCommand catSelectCommandForKeys(uint32_t keys_down)
{
    if ((keys_down & KEY_A) != 0u) return CAT_SELECT_CONFIRM;
    if ((keys_down & KEY_B) != 0u) return CAT_SELECT_BACK;
    if ((keys_down & KEY_LEFT) != 0u) return CAT_SELECT_PREVIOUS;
    if ((keys_down & KEY_RIGHT) != 0u) return CAT_SELECT_NEXT;
    return CAT_SELECT_NONE;
}

CatSelectCommand catSelectTouchCommandAt(int x, int y)
{
    const ChoiceSelectorView view = {8,72,240,64};
    ChoiceSelectorViewCommand command;
    if (x < 0 || x >= 256 || y < 0 || y >= 192) return CAT_SELECT_NONE;
    command = choiceSelectorViewTouchCommandAt(&view,x,y);
    if (command == CHOICE_VIEW_PREVIOUS) return CAT_SELECT_PREVIOUS;
    if (command == CHOICE_VIEW_NEXT) return CAT_SELECT_NEXT;
    if (y >= 144) return x < 128 ? CAT_SELECT_BACK : CAT_SELECT_CONFIRM;
    return CAT_SELECT_NONE;
}

#ifdef __NDS__
#include "audio_service.h"
#include "cat_selector.h"
CatSelectSceneResult catSelectSceneRun(CatSelectionSession *session)
{
    ChoiceSelector selector; bool dirty = true;
    if (session == 0 || !catSelectorInit(&selector,false,(CatChoice)session->player_cat) ||
        !catSelectScenePrepare(session->player_cat)) return CAT_SELECT_SCENE_UNAVAILABLE;
    while (1) {
        CatSelectCommand command; uint32_t keys;
        swiWaitForVBlank(); scanKeys(); keys = keysDown();
        command = catSelectCommandForKeys(keys);
        if (command == CAT_SELECT_NONE && (keys & KEY_TOUCH) != 0u) {
            touchPosition touch; touchRead(&touch); command = catSelectTouchCommandAt(touch.px,touch.py);
        }
        if (command == CAT_SELECT_BACK) return CAT_SELECT_SCENE_BACK;
        if (command == CAT_SELECT_CONFIRM) return CAT_SELECT_SCENE_CONFIRM;
        if (command == CAT_SELECT_PREVIOUS || command == CAT_SELECT_NEXT) {
            CatId next; choiceSelectorMove(&selector,command==CAT_SELECT_NEXT?1:-1);
            next=(CatId)choiceSelectorValue(&selector,CAT_ORANGE);
            catSelectionSetPlayer(session,next);
            if (!catSelectScenePrepare(next)) return CAT_SELECT_SCENE_UNAVAILABLE;
            dirty=true;
        }
        audioUpdate(); catSelectSceneDraw(session->player_cat,dirty); dirty=false;
    }
}
#else
CatSelectSceneResult catSelectSceneRun(CatSelectionSession *session)
{(void)session;return CAT_SELECT_SCENE_UNAVAILABLE;}
#endif
