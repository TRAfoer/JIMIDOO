#include "scene_font_profile.h"

FontProfileId sceneFontProfileResolve(SceneId scene, Language language,
                                      const SceneFontContext *context)
{
    bool debug_profile;
    bool battle_profile;

    if ((unsigned int)scene >= SCENE_COUNT ||
        (unsigned int)language >= LANG_COUNT) {
        return FONT_PROFILE_INVALID;
    }
    debug_profile = scene == SCENE_DEBUG ||
        (scene == SCENE_BATTLE && context != NULL && context->debug_battle);
    battle_profile = scene == SCENE_BATTLE;
    if (language == LANG_ZH_CN) {
        if (debug_profile) return JIMIDOO_FONT_PROFILE_DEBUG_ZH_CN;
        if (battle_profile) return JIMIDOO_FONT_PROFILE_BATTLE_ZH_CN;
        return JIMIDOO_FONT_PROFILE_UI_ZH_CN;
    }
    if (debug_profile) return JIMIDOO_FONT_PROFILE_DEBUG_EN;
    if (battle_profile) return JIMIDOO_FONT_PROFILE_BATTLE_EN;
    return JIMIDOO_FONT_PROFILE_UI_EN;
}
