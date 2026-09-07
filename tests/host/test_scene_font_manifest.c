#include <assert.h>
#include <stddef.h>
#include <stdint.h>

#include "font_catalog.h"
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
    request = build(SCENE_PREBATTLE, LANG_ZH_CN, &context);
    assertContainsText(&request, textGet(TEXT_PREBATTLE_TITLE));
    assertContainsText(&request, textGet(TEXT_CAT_ORANGE));
    assertContainsText(&request, textGet(TEXT_CAT_TABBY));
    assertContainsText(&request, textGet(TEXT_PLAYER_BUFFS));
    assertContainsText(&request, textGet(TEXT_BUFF_STRONG));
    assertContainsText(&request, textGet(TEXT_BUFF_RAGE_CAPACITY));
    assertContainsText(&request, "0123456789+");

    request = build(SCENE_PREBATTLE, LANG_EN, &context);
    assertContainsText(&request, textGet(TEXT_ENEMY_GROWTH));
    assertContainsText(&request, textGet(TEXT_STAT_BASE));
    assertContainsText(&request, textGet(TEXT_STAT_FINAL));

    request = build(SCENE_REWARD, LANG_EN, &context);
    assertContainsText(&request, textGet(TEXT_BUFF_CHOOSE_TITLE));
    assertContainsText(&request, textGet(TEXT_BUFF_STRONG));
    assertContainsText(&request, textGet(TEXT_BUFF_RAGE_CAPACITY));
}

static void assertEveryPrebattlePairFitsTheRuntimeAtlas(void)
{
    FontCatalog catalog;
    JimiDooGlyphRecord records[FONT_PRELOAD_CAPACITY];
    Language language;
    CatId player;
    CatId enemy;

    assert(fontCatalogOpen(&catalog,
        "../../nitrofs/fonts/jimidou_glyph_catalog.index.bin",
        "../../nitrofs/fonts/jimidou_glyph_catalog.data.bin"));
    for (language = LANG_ZH_CN; language < LANG_COUNT; ++language) {
        for (player = CAT_ORANGE; player < CAT_COUNT; ++player) {
            for (enemy = CAT_ORANGE; enemy < CAT_COUNT; ++enemy) {
                SceneFontContext context = {0};
                FontPreloadRequest request;
                FontCache cache;
                unsigned int index;

                context.player_cat = player;
                context.enemy_cat = enemy;
                request = build(SCENE_PREBATTLE, language, &context);
                assert(request.count <= FONT_PRELOAD_CAPACITY);
                for (index = 0U; index < request.count; ++index) {
                    assert(fontCatalogLookup(&catalog, request.codepoints[index],
                        &records[index], NULL, 0U) == FONT_CATALOG_FOUND);
                }
                assert(fontCacheLayout(&cache, records, request.count,
                                       1024U, 128U));
                assert(cache.image_bytes <= FONT_CACHE_MAX_IMAGE_BYTES);
            }
        }
    }
    fontCatalogClose(&catalog);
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
    assertEveryPrebattlePairFitsTheRuntimeAtlas();
    assertBattleAndDebugContainEveryRuntimeCaption();
    assertEverySceneCanRenderEitherLoadingFailure();
    return 0;
}
