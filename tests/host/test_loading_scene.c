#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "graphics_service.h"
#include "loading_scene.h"
#include "localization.h"

static unsigned int top_gradients;
static unsigned int top_rects;
static unsigned int right_side_rects;
static unsigned int sub_clears;
static unsigned int current_sub_rects;
static unsigned int previous_sub_rects;
static unsigned int maximum_sub_rects;
static unsigned int current_progress_segments;
static unsigned int maximum_progress_segments;
static unsigned int vblank_calls;
static bool saw_heading;
static bool saw_item_label;
static bool saw_text_capacity_failure;
static bool saw_glyph_load_failure;
static GraphicsFontPreloadStatus injected_preload_status;
static unsigned int injected_preload_calls;

int fontTextWidth(const char *text, unsigned int scale)
{
    (void)scale;
    return (int)strlen(text) * 4;
}

void graphicsFrameBegin(void) {}
void graphicsFrameEnd(void) {}
void graphicsTopFillGradient(uint16_t a, uint16_t b, uint16_t c, uint16_t d)
{
    (void)a;
    (void)b;
    (void)c;
    (void)d;
    ++top_gradients;
}
void graphicsTopFillRect(int x, int y, int width, int height, uint16_t color)
{
    (void)y;
    (void)height;
    (void)color;
    assert(x >= 0 && width > 0 && x + width <= 256);
    ++top_rects;
    if (x >= 128) ++right_side_rects;
}
void graphicsSubClear(uint16_t color)
{
    (void)color;
    if (sub_clears != 0u) {
        assert(current_sub_rects >= previous_sub_rects);
        previous_sub_rects = current_sub_rects;
        if (current_sub_rects > maximum_sub_rects) {
            maximum_sub_rects = current_sub_rects;
        }
        if (current_progress_segments > maximum_progress_segments) {
            maximum_progress_segments = current_progress_segments;
        }
    }
    current_sub_rects = 0u;
    current_progress_segments = 0u;
    ++sub_clears;
}
void graphicsSubFillRect(int x, int y, int width, int height, uint16_t color)
{
    (void)color;
    assert(x >= 0 && y >= 0 && width > 0 && height > 0);
    assert(x + width <= 256 && y + height <= 192);
    ++current_sub_rects;
    if (y == 142 && width == 14 && height == 14) {
        ++current_progress_segments;
    }
}
void graphicsTextDrawTop(int x, int y, unsigned int scale, uint16_t color,
                         const char *text)
{
    (void)x;
    (void)y;
    (void)scale;
    (void)color;
    (void)text;
    assert(!"Loading must not use active-cache top text");
}
void graphicsTextDrawSub(int x, int y, unsigned int scale, uint16_t color,
                         const char *text)
{
    (void)x;
    (void)y;
    (void)scale;
    (void)color;
    (void)text;
    assert(!"Loading must not use active-cache sub text");
}
void graphicsBootstrapTextDrawSub(int x, int y, unsigned int scale,
                                  uint16_t color, const char *text)
{
    (void)x;
    (void)y;
    (void)scale;
    (void)color;
    if (strcmp(text, textGet(TEXT_LOADING_HEADING)) == 0) {
        saw_heading = true;
    }
    if (strstr(text, textGet(TEXT_LOADING_CURRENT_ITEM)) != NULL) {
        saw_item_label = true;
    }
    if (strcmp(text, textGet(TEXT_LOADING_ERROR_TOO_MUCH_TEXT)) == 0) {
        saw_text_capacity_failure = true;
    }
    if (strcmp(text, textGet(TEXT_LOADING_ERROR_GLYPH_LOAD)) == 0) {
        saw_glyph_load_failure = true;
    }
}

GraphicsFontPreloadStatus graphicsFontPreload(
    const FontPreloadRequest *request, FontLoadProgressCallback callback,
    void *context)
{
    unsigned int loaded;

    assert(request != NULL);
    ++injected_preload_calls;
    for (loaded = 1u; loaded <= request->count; ++loaded) {
        callback(loaded, request->count + 1u, context);
    }
    return injected_preload_status;
}

static void waitForVBlank(void *context)
{
    (void)context;
    ++vblank_calls;
}

static void resetObservations(void)
{
    top_gradients = 0u;
    top_rects = 0u;
    right_side_rects = 0u;
    sub_clears = 0u;
    current_sub_rects = 0u;
    previous_sub_rects = 0u;
    maximum_sub_rects = 0u;
    current_progress_segments = 0u;
    maximum_progress_segments = 0u;
    vblank_calls = 0u;
    saw_heading = false;
    saw_item_label = false;
    saw_text_capacity_failure = false;
    saw_glyph_load_failure = false;
    injected_preload_calls = 0u;
}

static void assertPreloadFailureRemainsVisible(
    Language language, GraphicsFontPreloadStatus preload_status,
    LoadingSceneFailure expected_failure)
{
    FontPreloadRequest request = {0};
    unsigned int clears_after_failure;

    resetObservations();
    request.count = 10u;
    injected_preload_status = preload_status;
    loadingSceneBegin(language, "Glyph cache", waitForVBlank, NULL);
    assert(loadingScenePreloadFont(&request) == preload_status);
    assert(injected_preload_calls == 1u);
    clears_after_failure = sub_clears;
    assert(expected_failure == LOADING_SCENE_FAILURE_TEXT_CAPACITY ?
           saw_text_capacity_failure : saw_glyph_load_failure);
    assert(current_progress_segments < 12u);
    assert(maximum_progress_segments < 12u);

    loadingSceneReport(10u, 10u, NULL);
    loadingSceneFinish();
    assert(sub_clears == clears_after_failure);
    assert(current_progress_segments < 12u);
    assert(maximum_progress_segments < 12u);
}

static void assertLoadingPresentation(Language language)
{
    unsigned int clears_before_finish;

    resetObservations();
    loadingSceneBegin(language, "Glyph cache", waitForVBlank, NULL);
    loadingSceneReport(1u, 10u, NULL);
    loadingSceneReport(6u, 10u, NULL);
    loadingSceneReport(4u, 10u, NULL);
    loadingSceneReport(10u, 10u, NULL);
    clears_before_finish = sub_clears;
    loadingSceneFinish();

    assert(current_sub_rects >= previous_sub_rects);
    if (current_sub_rects > maximum_sub_rects) {
        maximum_sub_rects = current_sub_rects;
    }
    assert(top_gradients > 0u);
    assert(top_rects >= 8u);
    assert(right_side_rects > 0u);
    assert(sub_clears > 0u);
    assert(sub_clears == clears_before_finish + 1u);
    assert(maximum_sub_rects > 4u);
    assert(saw_heading);
    assert(saw_item_label);
    assert(vblank_calls >= 12u);
}

int main(void)
{
    assertLoadingPresentation(LANG_ZH_CN);
    assertLoadingPresentation(LANG_EN);
    assertPreloadFailureRemainsVisible(
        LANG_ZH_CN, GRAPHICS_FONT_PRELOAD_WORKING_SET_TOO_LARGE,
        LOADING_SCENE_FAILURE_TEXT_CAPACITY);
    assertPreloadFailureRemainsVisible(
        LANG_EN, GRAPHICS_FONT_PRELOAD_UPLOAD_ERROR,
        LOADING_SCENE_FAILURE_GLYPH_LOAD);
    return 0;
}
