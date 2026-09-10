#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#include "font_profile.h"
#include "scene_font_manifest.h"
#include "scene_font_profile.h"

static FontCache profile_caches[FONT_PROFILE_COUNT];
static bool profile_loaded[FONT_PROFILE_COUNT];
static uint8_t profile_pixels[FONT_CACHE_MAX_IMAGE_BYTES];

static const FontCache *loadProfile(FontProfileId profile)
{
    if (!profile_loaded[profile]) {
        JimiDooFontProfileDescriptor descriptor =
            jimidou_font_profiles[profile];
        const char *filename = strrchr(descriptor.path, '/');
        char path[160];

        assert(filename != NULL);
        (void)snprintf(path, sizeof(path), "../../nitrofs/fonts/%s",
                       filename + 1);
        descriptor.path = path;
        assert(fontProfileLoad(&descriptor, &profile_caches[profile],
                               profile_pixels, sizeof(profile_pixels),
                               NULL, NULL) == FONT_PROFILE_LOAD_OK);
        profile_loaded[profile] = true;
    }
    return &profile_caches[profile];
}

static void testFormalScenesShareOneLanguageProfile(void)
{
    SceneFontContext context = {0};

    assert(sceneFontProfileResolve(SCENE_TITLE, LANG_ZH_CN, &context) ==
           FONT_PROFILE_GAME_ZH_CN);
    assert(sceneFontProfileResolve(SCENE_PREBATTLE, LANG_ZH_CN, &context) ==
           FONT_PROFILE_GAME_ZH_CN);
    assert(sceneFontProfileResolve(SCENE_BATTLE, LANG_ZH_CN, &context) ==
           FONT_PROFILE_GAME_ZH_CN);
    assert(sceneFontProfileResolve(SCENE_TITLE, LANG_EN, &context) ==
           FONT_PROFILE_GAME_EN);
    context.debug_battle = true;
    assert(sceneFontProfileResolve(SCENE_BATTLE, LANG_EN, &context) ==
           FONT_PROFILE_DEBUG_EN);
    assert(sceneFontProfileResolve(SCENE_DEBUG, LANG_ZH_CN, NULL) ==
           FONT_PROFILE_DEBUG_ZH_CN);
}

static void testEveryManifestCodepointExistsInItsProfile(void)
{
    unsigned int language;
    unsigned int scene;
    unsigned int player;
    unsigned int enemy;
    unsigned int save_warning;
    unsigned int audio_muted;
    unsigned int debug_battle;

    for (language = 0U; language < LANG_COUNT; ++language) {
        for (scene = 0U; scene < SCENE_COUNT; ++scene) {
            for (player = 0U; player < CAT_COUNT; ++player) {
                for (enemy = 0U; enemy < CAT_COUNT; ++enemy) {
                    for (save_warning = 0U; save_warning < 2U; ++save_warning) {
                        for (audio_muted = 0U; audio_muted < 2U; ++audio_muted) {
                            for (debug_battle = 0U; debug_battle < 2U;
                                 ++debug_battle) {
                                SceneFontContext context = {0};
                                FontPreloadRequest request;
                                FontProfileId profile;
                                const FontCache *cache;
                                unsigned int index;

                                context.player_cat = (CatId)player;
                                context.enemy_cat = (CatId)enemy;
                                context.save_warning = save_warning != 0U;
                                context.audio_muted = audio_muted != 0U;
                                context.debug_battle = debug_battle != 0U;
                                assert(sceneFontManifestBuild(
                                    (SceneId)scene, (Language)language,
                                    &context, &request));
                                profile = sceneFontProfileResolve(
                                    (SceneId)scene, (Language)language,
                                    &context);
                                assert(profile != FONT_PROFILE_INVALID);
                                cache = loadProfile(profile);
                                for (index = 0U; index < request.count;
                                     ++index) {
                                    assert(fontCacheFind(
                                        cache, request.codepoints[index]) !=
                                           NULL);
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}

static void testInvalidInputsReturnInvalidProfile(void)
{
    SceneFontContext context = {0};

    assert(sceneFontProfileResolve(SCENE_COUNT, LANG_EN, &context) ==
           FONT_PROFILE_INVALID);
    assert(sceneFontProfileResolve(SCENE_TITLE, LANG_COUNT, &context) ==
           FONT_PROFILE_INVALID);
}

int main(void)
{
    testFormalScenesShareOneLanguageProfile();
    testEveryManifestCodepointExistsInItsProfile();
    testInvalidInputsReturnInvalidProfile();
    puts("scene font profile tests passed");
    return 0;
}
