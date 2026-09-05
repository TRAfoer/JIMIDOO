#include <assert.h>
#include <stddef.h>
#include <stdint.h>

#include "font_layout.h"
#include "localization.h"
#include "scene_font_manifest.h"

static void assertContainsText(const FontPreloadRequest *request,
                               const char *text)
{
    uint32_t codepoint;

    while (fontUtf8Next(&text, &codepoint)) {
        assert(fontPreloadRequestContains(request, codepoint));
    }
}

static FontPreloadRequest build(SceneId scene, Language language,
                                const SceneFontContext *context)
{
    FontPreloadRequest request;

    assert(sceneFontManifestBuild(scene, language, context, &request));
    return request;
}

static void assertTitleAndSelectorsContainTheirVisibleLabels(void)
{
    SceneFontContext context = {0};
    FontPreloadRequest request;

    context.player_cat = CAT_ORANGE;
    context.enemy_cat = CAT_TABBY;
    request = build(SCENE_TITLE, LANG_ZH_CN, &context);
    assertContainsText(&request, textGet(TEXT_GAME_TITLE));
    assertContainsText(&request, textGet(TEXT_TITLE_LANGUAGE_TOGGLE));

    request = build(SCENE_CAT_SELECTOR, LANG_EN, &context);
    assertContainsText(&request, textGet(TEXT_SELECT_CAT_TITLE));
    assertContainsText(&request, textGet(TEXT_CAT_ORANGE));
    assertContainsText(&request, textGet(TEXT_CAT_BANANA));
    assertContainsText(&request, "0123456789.");

    request = build(SCENE_CRISIS_SELECTOR, LANG_ZH_CN, &context);
    assertContainsText(&request, textGet(TEXT_SELECT_CRISIS_TITLE));
    assertContainsText(&request, textGet(TEXT_CHALLENGE_RANGE));
    assertContainsText(&request, "0123456789<->AB");
}

static void assertPreviewPagesAndRewardContainDynamicPageText(void)
{
    SceneFontContext context = {0};
    FontPreloadRequest request;

    context.player_cat = CAT_ORANGE;
    context.enemy_cat = CAT_TABBY;
    request = build(SCENE_PREBATTLE_OVERVIEW, LANG_ZH_CN, &context);
    assertContainsText(&request, textGet(TEXT_PREBATTLE_TITLE));
    assertContainsText(&request, textGet(TEXT_CAT_ORANGE));
    assertContainsText(&request, textGet(TEXT_CAT_TABBY));

    request = build(SCENE_PREBATTLE_PLAYER_BUFFS, LANG_ZH_CN, &context);
    assertContainsText(&request, textGet(TEXT_PLAYER_BUFFS));
    assertContainsText(&request, textGet(TEXT_BUFF_STRONG));
    assertContainsText(&request, textGet(TEXT_BUFF_RAGE_CAPACITY));
    assertContainsText(&request, "0123456789+");

    request = build(SCENE_PREBATTLE_ENEMY_GROWTH, LANG_EN, &context);
    assertContainsText(&request, textGet(TEXT_ENEMY_GROWTH));
    assertContainsText(&request, textGet(TEXT_STAT_BASE));
    assertContainsText(&request, textGet(TEXT_STAT_FINAL));

    request = build(SCENE_REWARD, LANG_EN, &context);
    assertContainsText(&request, textGet(TEXT_BUFF_CHOOSE_TITLE));
    assertContainsText(&request, textGet(TEXT_BUFF_STRONG));
    assertContainsText(&request, textGet(TEXT_BUFF_RAGE_CAPACITY));
}

static void assertBattleAndDebugContainEveryRuntimeCaption(void)
{
    SceneFontContext context = {0};
    FontPreloadRequest request;
    GameTextId id;

    context.player_cat = CAT_MAODIE;
    context.enemy_cat = CAT_CHOUJU;
    context.debug_battle = true;
    request = build(SCENE_BATTLE, LANG_ZH_CN, &context);
    assertContainsText(&request, "0123456789+-%./:LRAY");
    for (id = TEXT_ACTION_HISS; id <= TEXT_ACTION_CHEW_GUM; ++id) {
        assertContainsText(&request, textGet(id));
    }
    for (id = TEXT_STATUS_HP; id <= TEXT_STATUS_SAVING; ++id) {
        assertContainsText(&request, textGet(id));
    }
    assertContainsText(&request, textGet(TEXT_CAT_MAODIE));
    assertContainsText(&request, textGet(TEXT_CAT_CHOUJU));

    request = build(SCENE_DEBUG, LANG_EN, &context);
    assertContainsText(&request, textGet(TEXT_DEBUG_TITLE));
    assertContainsText(&request, textGet(TEXT_CHOICE_RANDOM));
    assertContainsText(&request, textGet(TEXT_CAT_ORANGE));
    assertContainsText(&request, textGet(TEXT_CAT_BANANA));
    assertContainsText(&request, "0123456789%<>?LRAY.-:");
}

static void assertEverySceneCanRenderEitherLoadingFailure(void)
{
    SceneFontContext context = {0};
    SceneId scene;

    context.player_cat = CAT_ORANGE;
    context.enemy_cat = CAT_TABBY;
    for (scene = SCENE_TITLE; scene < SCENE_COUNT; ++scene) {
        FontPreloadRequest request = build(scene, LANG_ZH_CN, &context);
        assertContainsText(&request,
            "文字过多字形载入失败Too much textGlyph loading failed");
    }
}

int main(void)
{
    assertTitleAndSelectorsContainTheirVisibleLabels();
    assertPreviewPagesAndRewardContainDynamicPageText();
    assertBattleAndDebugContainEveryRuntimeCaption();
    assertEverySceneCanRenderEitherLoadingFailure();
    return 0;
}
