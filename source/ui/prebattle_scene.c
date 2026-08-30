#include "prebattle_scene.h"

#include <nds.h>

static PrebattleScenePagePreloader page_preloader;

void prebattleSceneSetPagePreloader(PrebattleScenePagePreloader preloader)
{
    page_preloader = preloader;
}

bool prebattleScenePreloadView(const PrebattleContext *context,
                               PrebattleViewMode mode)
{
    return page_preloader == NULL || page_preloader(context, mode);
}

PrebattleCommand prebattleCommandForKeys(uint32_t keys_down)
{
    if ((keys_down & KEY_A) != 0u) return PREBATTLE_START;
    if ((keys_down & KEY_B) != 0u) return PREBATTLE_BACK;
    return PREBATTLE_NONE;
}

PrebattleCommand prebattleTouchCommandAt(int x, int y)
{
    if (x < 0 || x >= 256 || y < 144 || y >= 192) return PREBATTLE_NONE;
    return x < 128 ? PREBATTLE_BACK : PREBATTLE_START;
}

PrebattleViewMode prebattleViewModeForInput(uint32_t keys_held,
                                            bool touch_held, int x, int y)
{
    if ((keys_held & KEY_L) != 0u) return PREBATTLE_VIEW_PLAYER_BUFFS;
    if ((keys_held & KEY_R) != 0u) return PREBATTLE_VIEW_ENEMY_GROWTH;
    if (touch_held && y >= 8 && y < 48 && x >= 0 && x < 256) {
        return x < 128 ? PREBATTLE_VIEW_PLAYER_BUFFS :
                         PREBATTLE_VIEW_ENEMY_GROWTH;
    }
    return PREBATTLE_VIEW_OVERVIEW;
}

#ifdef __NDS__
#include "audio_service.h"

PrebattleSceneResult prebattleSceneRun(const PrebattleContext *context,
                                       bool save_warning)
{
    bool dirty = true;
    PrebattleViewMode previous_mode = PREBATTLE_VIEW_OVERVIEW;
    if (!prebattleScenePrepare(context)) return PREBATTLE_SCENE_UNAVAILABLE;
    while (1) {
        PrebattleCommand command;
        PrebattleViewMode mode;
        uint32_t keys_down;
        uint32_t keys_held;
        bool touch_held;
        int touch_x = 0;
        int touch_y = 0;
        swiWaitForVBlank();
        scanKeys();
        keys_down = keysDown();
        keys_held = keysHeld();
        touch_held = (keys_held & KEY_TOUCH) != 0u;
        if (touch_held) {
            touchPosition touch;
            touchRead(&touch);
            touch_x = touch.px;
            touch_y = touch.py;
        }
        command = prebattleCommandForKeys(keys_down);
        if (command == PREBATTLE_NONE && (keys_down & KEY_TOUCH) != 0u) {
            command = prebattleTouchCommandAt(touch_x, touch_y);
        }
        if (command == PREBATTLE_BACK) return PREBATTLE_SCENE_BACK;
        if (command == PREBATTLE_START) return PREBATTLE_SCENE_START;
        mode = prebattleViewModeForInput(keys_held, touch_held,
                                         touch_x, touch_y);
        if (mode != previous_mode) {
            if (!prebattleScenePreloadView(context, mode)) {
                return PREBATTLE_SCENE_UNAVAILABLE;
            }
            dirty = true;
            previous_mode = mode;
        }
        audioUpdate();
        prebattleSceneDraw(context, mode, dirty, save_warning);
        dirty = false;
    }
}
#else
PrebattleSceneResult prebattleSceneRun(const PrebattleContext *context,
                                       bool save_warning)
{
    (void)context;
    (void)save_warning;
    return PREBATTLE_SCENE_UNAVAILABLE;
}
#endif
