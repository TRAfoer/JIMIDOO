#include "scene_font_manifest.h"

#include "game_terms.h"

static bool addTextId(FontPreloadRequest *request, GameTextId id)
{
    return fontPreloadRequestAddText(request, textGet(id));
}

static bool addTextRange(FontPreloadRequest *request, GameTextId first,
                         GameTextId last)
{
    GameTextId id;

    for (id = first; id <= last; ++id) {
        if (!addTextId(request, id)) {
            return false;
        }
    }
    return true;
}

static bool addAllCatNames(FontPreloadRequest *request)
{
    return addTextRange(request, TEXT_CAT_ORANGE, TEXT_CAT_BANANA);
}

static bool addCommon(FontPreloadRequest *request)
{
    return fontPreloadRequestAddText(
        request,
        " 0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz"
        "+-%./:<>?[]加载中文字过多字形载入失败"
        "Too much textGlyph loading failed");
}

static bool addNavigation(FontPreloadRequest *request)
{
    return addTextId(request, TEXT_MENU_BACK) &&
           addTextId(request, TEXT_MENU_CONFIRM) &&
           addTextId(request, TEXT_ERROR_SAVE_FAILED);
}

static bool addFighterStats(FontPreloadRequest *request)
{
    return addTextId(request, TEXT_STATUS_HP) &&
           addTextId(request, TEXT_STATUS_ATTACK) &&
           addTextId(request, TEXT_STATUS_RAGE_GAIN) &&
           addTextId(request, TEXT_STATUS_HEAL_RATE) &&
           addTextId(request, TEXT_STATUS_RAGE_CAP) &&
           addTextId(request, TEXT_STATUS_COOLDOWN) &&
           addTextId(request, TEXT_UNIT_SECONDS_SHORT);
}

static bool addPrebattleNavigation(FontPreloadRequest *request)
{
    return addTextId(request, TEXT_PLAYER_BUFFS) &&
           addTextId(request, TEXT_ENEMY_GROWTH) &&
           addTextId(request, TEXT_PREBATTLE_TITLE) &&
           addTextId(request, TEXT_PREBATTLE_START) &&
           addTextId(request, TEXT_MENU_BACK) &&
           addTextId(request, TEXT_ERROR_SAVE_FAILED);
}

static bool buildScene(SceneId scene, const SceneFontContext *context,
                       FontPreloadRequest *request)
{
    CatId player = context != NULL ? context->player_cat : CAT_ORANGE;
    CatId enemy = context != NULL ? context->enemy_cat : CAT_TABBY;

    if ((unsigned int)player >= CAT_COUNT) player = CAT_ORANGE;
    if ((unsigned int)enemy >= CAT_COUNT) enemy = CAT_TABBY;
    switch (scene) {
        case SCENE_TITLE:
            return addTextId(request, TEXT_GAME_TITLE) &&
                   addTextId(request, TEXT_TITLE_LANGUAGE_TOGGLE) &&
                   addTextId(request, TEXT_ERROR_AUDIO_MUTED) &&
                   addTextId(request, TEXT_ERROR_SAVE_FAILED);
        case SCENE_CAT_SELECTOR:
            return addTextId(request, TEXT_SELECT_CAT_TITLE) &&
                   addAllCatNames(request) && addNavigation(request) &&
                   addFighterStats(request);
        case SCENE_CRISIS_SELECTOR:
            return addTextId(request, TEXT_SELECT_CRISIS_TITLE) &&
                   addTextId(request, TEXT_STATUS_GLOBAL_STATUS) &&
                   addTextId(request, TEXT_PREBATTLE_CRISIS) &&
                   addTextId(request, TEXT_CHALLENGE_RANGE) &&
                   addNavigation(request);
        case SCENE_PREBATTLE_OVERVIEW:
            return addPrebattleNavigation(request) &&
                   addTextId(request, TEXT_PREBATTLE_CRISIS) &&
                   addTextId(request, TEXT_CAT_NAME(player)) &&
                   addTextId(request, TEXT_CAT_NAME(enemy)) &&
                   addFighterStats(request);
        case SCENE_PREBATTLE_PLAYER_BUFFS:
            return addPrebattleNavigation(request) &&
                   addTextRange(request, TEXT_BUFF_STRONG,
                                TEXT_BUFF_RAGE_CAPACITY) &&
                   addTextId(request, TEXT_BUFF_LEVEL);
        case SCENE_PREBATTLE_ENEMY_GROWTH:
            return addPrebattleNavigation(request) &&
                   addTextId(request, TEXT_STATUS_HP) &&
                   addTextId(request, TEXT_STATUS_ATTACK) &&
                   addTextId(request, TEXT_STATUS_COOLDOWN) &&
                   addTextId(request, TEXT_STAT_BASE) &&
                   addTextId(request, TEXT_STAT_FINAL) &&
                   addTextId(request, TEXT_NO_SPECIALIZATION);
        case SCENE_BATTLE:
            return addTextRange(request, TEXT_ACTION_HISS,
                                TEXT_ACTION_CHEW_GUM) &&
                   addTextRange(request, TEXT_STATUS_HP,
                                TEXT_STATUS_SAVING) &&
                   addTextId(request, TEXT_CAT_NAME(player)) &&
                   addTextId(request, TEXT_CAT_NAME(enemy)) &&
                   (context == NULL || !context->debug_battle ||
                    (addTextId(request, TEXT_DEBUG_AI_PROFILE) &&
                     addTextId(request, TEXT_DEBUG_AI_MEMORY) &&
                     addTextId(request, TEXT_DEBUG_AI_OBSERVATION) &&
                     addTextRange(request, TEXT_AI_PROFILE_AGGRESSIVE,
                                  TEXT_AI_PROFILE_TRICKSTER)));
        case SCENE_REWARD:
            return addTextId(request, TEXT_BUFF_CHOOSE_TITLE) &&
                   addTextId(request, TEXT_REWARD_COUNT) &&
                   addTextId(request, TEXT_MENU_CONFIRM) &&
                   addTextId(request, TEXT_STATUS_SAVING) &&
                   addTextId(request, TEXT_ERROR_SAVE_FAILED) &&
                   addTextRange(request, TEXT_BUFF_STRONG,
                                TEXT_BUFF_RAGE_CAPACITY);
        case SCENE_DEBUG:
            return addTextId(request, TEXT_DEBUG_TITLE) &&
                   addTextId(request, TEXT_CHOICE_RANDOM) &&
                   addTextId(request, TEXT_STATUS_GLOBAL_STATUS) &&
                   addTextId(request, TEXT_PREBATTLE_CRISIS) &&
                   addTextId(request, TEXT_REWARD_COUNT) &&
                   addTextId(request, TEXT_MENU_BACK) &&
                   addTextId(request, TEXT_PREBATTLE_START) &&
                   addAllCatNames(request) && addFighterStats(request);
        default:
            return false;
    }
}

bool sceneFontManifestBuild(SceneId scene, Language language,
                            const SceneFontContext *context,
                            FontPreloadRequest *request)
{
    FontPreloadRequest staged;

    if (request == NULL || (unsigned int)scene >= SCENE_COUNT ||
        (unsigned int)language >= LANG_COUNT) {
        return false;
    }
    textSetLanguage(language);
    fontPreloadRequestInit(&staged);
    if (!addCommon(&staged) || !buildScene(scene, context, &staged)) {
        return false;
    }
    *request = staged;
    return true;
}
