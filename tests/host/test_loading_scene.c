#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "graphics_service.h"
#include "loading_scene.h"
#include "localization.h"

static unsigned int top_dim_calls;
static unsigned int sub_dim_calls;
static unsigned int sub_clears;
static unsigned int background_next_calls;
static unsigned int background_load_calls;
static unsigned int background_draw_calls;
static unsigned int background_reset_calls;
static unsigned int vblank_calls;
static unsigned int top_heading_draws;
static unsigned int sub_heading_draws;
static int top_heading_x;
static int top_heading_y;
static int sub_heading_x;
static int sub_heading_y;
static bool top_text_capacity_failure;
static bool top_glyph_load_failure;
static bool sub_text_capacity_failure;
static bool sub_glyph_load_failure;
static bool previous_frame_available;
static bool background_load_succeeds;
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
    (void)x;
    (void)y;
    (void)width;
    (void)height;
    (void)color;
    assert(!"Loading must use a battle background, not a top-screen fill");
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
        top_text_capacity_failure = true;
    }
    if (strcmp(text, textGet(TEXT_LOADING_ERROR_GLYPH_LOAD)) == 0) {
        top_glyph_load_failure = true;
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
        sub_text_capacity_failure = true;
    }
    if (strcmp(text, textGet(TEXT_LOADING_ERROR_GLYPH_LOAD)) == 0) {
        sub_glyph_load_failure = true;
    }
}

BattleBackgroundId battleBackgroundNext(uint32_t *state, uint32_t entropy)
{
    (void)entropy;
    assert(state != NULL);
    ++background_next_calls;
    *state += 1u;
    return (BattleBackgroundId)(*state % BATTLE_BACKGROUND_COUNT);
}

bool battleBackgroundLoad(BattleBackgroundId background)
{
    assert((unsigned int)background < BATTLE_BACKGROUND_COUNT);
    ++background_load_calls;
    return background_load_succeeds;
}

void battleBackgroundDraw(void)
{
    ++background_draw_calls;
}

void battleBackgroundReset(void)
{
    ++background_reset_calls;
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
    top_dim_calls = 0u;
    sub_dim_calls = 0u;
    sub_clears = 0u;
    background_next_calls = 0u;
    background_load_calls = 0u;
    background_draw_calls = 0u;
    background_reset_calls = 0u;
    vblank_calls = 0u;
    top_heading_draws = 0u;
    sub_heading_draws = 0u;
    top_heading_x = -1;
    top_heading_y = -1;
    sub_heading_x = -1;
    sub_heading_y = -1;
    top_text_capacity_failure = false;
    top_glyph_load_failure = false;
    sub_text_capacity_failure = false;
    sub_glyph_load_failure = false;
    background_load_succeeds = true;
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
    if (expected_failure == LOADING_SCENE_FAILURE_TEXT_CAPACITY) {
        assert(top_text_capacity_failure && sub_text_capacity_failure);
    } else {
        assert(top_glyph_load_failure && sub_glyph_load_failure);
    }
    assert(top_dim_calls == 1u);
    assert(sub_dim_calls == 1u);
    assert(background_load_calls == 1u);
    assert(background_draw_calls == 1u);

    loadingSceneReport(10u, 10u, NULL);
    loadingSceneFinish();
    assert(sub_clears == clears_after_failure);
    assert(top_dim_calls == 1u);
    assert(sub_dim_calls == 1u);
    assert(background_reset_calls == 0u);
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
    assert(top_dim_calls == 1u);
    assert(sub_dim_calls == (has_previous ? 1u : 0u));
    assert(sub_clears == (has_previous ? 0u : 1u));
    assert(background_next_calls == 1u);
    assert(background_load_calls == 1u);
    assert(background_draw_calls == 1u);
    assert(background_reset_calls == 1u);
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
