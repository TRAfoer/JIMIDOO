#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "graphics_service.h"
#include "loading_scene.h"
#include "localization.h"

static unsigned int top_rects;
static unsigned int top_full_black_rects;
static unsigned int top_dim_calls;
static unsigned int sub_dim_calls;
static unsigned int sub_clears;
static unsigned int vblank_calls;
static unsigned int top_heading_draws;
static unsigned int sub_heading_draws;
static int top_heading_x;
static int top_heading_y;
static int sub_heading_x;
static int sub_heading_y;
static bool saw_text_capacity_failure;
static bool saw_glyph_load_failure;
static bool previous_frame_available;
static GraphicsFontPreloadStatus injected_preload_status;
static unsigned int injected_preload_calls;

int fontTextWidth(const char *text, unsigned int scale)
{
    (void)text;
    (void)scale;
    return 48;
}

void graphicsFrameBegin(void) {}
void graphicsFrameEnd(void) {}
bool graphicsPreviousFrameAvailable(void)
{
    return previous_frame_available;
}
void graphicsTopDim(void)
{
    ++top_dim_calls;
}
void graphicsSubDim(void)
{
    ++sub_dim_calls;
}
void graphicsTopFillGradient(uint16_t a, uint16_t b, uint16_t c, uint16_t d)
{
    (void)a;
    (void)b;
    (void)c;
    (void)d;
    assert(!"Loading must not draw the retired alley gradient");
}
void graphicsTopFillRect(int x, int y, int width, int height, uint16_t color)
{
    assert(x >= 0 && width > 0 && x + width <= 256);
    assert(y >= 0 && height > 0 && y + height <= 192);
    ++top_rects;
    if (x == 0 && y == 0 && width == 256 && height == 192 && color == 0u) {
        ++top_full_black_rects;
    }
}
void graphicsSubClear(uint16_t color)
{
    assert(color == 0u);
    ++sub_clears;
}
void graphicsSubFillRect(int x, int y, int width, int height, uint16_t color)
{
    (void)color;
    assert(x >= 0 && y >= 0 && width > 0 && height > 0);
    assert(x + width <= 256 && y + height <= 192);
    assert(!"Loading must not draw cards, decorations, or a progress bar");
}
void graphicsTextDrawTop(int x, int y, unsigned int scale, uint16_t color,
                         const char *text)
{
    (void)scale;
    (void)color;
    if (strcmp(text, textGet(TEXT_LOADING_HEADING)) == 0) {
        ++top_heading_draws;
        top_heading_x = x;
        top_heading_y = y;
    }
    if (strcmp(text, textGet(TEXT_LOADING_ERROR_TOO_MUCH_TEXT)) == 0) {
        saw_text_capacity_failure = true;
    }
    if (strcmp(text, textGet(TEXT_LOADING_ERROR_GLYPH_LOAD)) == 0) {
        saw_glyph_load_failure = true;
    }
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
        ++sub_heading_draws;
        sub_heading_x = x;
        sub_heading_y = y;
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
    top_rects = 0u;
    top_full_black_rects = 0u;
    top_dim_calls = 0u;
    sub_dim_calls = 0u;
    sub_clears = 0u;
    vblank_calls = 0u;
    top_heading_draws = 0u;
    sub_heading_draws = 0u;
    top_heading_x = -1;
    top_heading_y = -1;
    sub_heading_x = -1;
    sub_heading_y = -1;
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
    previous_frame_available = true;
    request.count = 10u;
    injected_preload_status = preload_status;
    loadingSceneBegin(language, "Glyph cache", waitForVBlank, NULL);
    assert(loadingScenePreloadFont(&request) == preload_status);
    assert(injected_preload_calls == 1u);
    clears_after_failure = sub_clears;
    assert(expected_failure == LOADING_SCENE_FAILURE_TEXT_CAPACITY ?
           saw_text_capacity_failure : saw_glyph_load_failure);
    assert(top_dim_calls == 1u);
    assert(sub_dim_calls == 1u);

    loadingSceneReport(10u, 10u, NULL);
    loadingSceneFinish();
    assert(sub_clears == clears_after_failure);
    assert(top_dim_calls == 1u);
    assert(sub_dim_calls == 1u);
}

static void assertLoadingPresentation(Language language, bool has_previous)
{
    unsigned int vblanks_before_report;

    resetObservations();
    previous_frame_available = has_previous;
    loadingSceneBegin(language, "Glyph cache", waitForVBlank, NULL);
    vblanks_before_report = vblank_calls;
    loadingSceneReport(1u, 10u, NULL);
    loadingSceneReport(6u, 10u, NULL);
    loadingSceneReport(4u, 10u, NULL);
    loadingSceneReport(10u, 10u, NULL);
    assert(vblank_calls == vblanks_before_report);
    loadingSceneFinish();

    assert(top_heading_draws == 1u);
    assert(sub_heading_draws == 1u);
    assert(top_heading_x == 104 && top_heading_y == 84);
    assert(sub_heading_x == 104 && sub_heading_y == 84);
    assert(top_dim_calls == (has_previous ? 1u : 0u));
    assert(sub_dim_calls == (has_previous ? 1u : 0u));
    assert(top_full_black_rects == (has_previous ? 0u : 1u));
    assert(sub_clears == (has_previous ? 0u : 1u));
    assert(top_rects == (has_previous ? 0u : 1u));
    assert(vblank_calls >= 12u);
}

int main(void)
{
    assertLoadingPresentation(LANG_ZH_CN, false);
    assertLoadingPresentation(LANG_EN, true);
    assertPreloadFailureRemainsVisible(
        LANG_ZH_CN, GRAPHICS_FONT_PRELOAD_WORKING_SET_TOO_LARGE,
        LOADING_SCENE_FAILURE_TEXT_CAPACITY);
    assertPreloadFailureRemainsVisible(
        LANG_EN, GRAPHICS_FONT_PRELOAD_UPLOAD_ERROR,
        LOADING_SCENE_FAILURE_GLYPH_LOAD);
    return 0;
}
