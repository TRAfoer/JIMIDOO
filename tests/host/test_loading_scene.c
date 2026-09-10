#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include <nds.h>

#include "graphics_service.h"
#include "loading_scene.h"
#include "localization.h"

static unsigned int top_dim_calls;
static unsigned int sub_dim_calls;
static unsigned int sub_clears;
static unsigned int sub_fill_calls;
static unsigned int progress_fill_calls;
static unsigned int last_progress_fill_width;
static unsigned int service_calls;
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
static unsigned int last_visible_percent;
static bool saw_zero_percent;
static bool progress_fill_never_decreased;
static bool top_text_capacity_failure;
static bool top_glyph_load_failure;
static bool sub_text_capacity_failure;
static bool sub_glyph_load_failure;
static bool previous_frame_available;
static bool background_load_succeeds;
static GraphicsFontPreloadStatus injected_preload_status;
static unsigned int injected_preload_calls;
static unsigned int frame_begin_calls;
static uint32_t fake_microseconds;

int fontTextWidth(const char *text, unsigned int scale)
{
    (void)text;
    (void)scale;
    return 48;
}

void graphicsFrameBegin(void)
{
    ++frame_begin_calls;
}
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
    assert(x >= 0 && y >= 0 && width > 0 && height > 0);
    assert(x + width <= 256 && y + height <= 192);
    ++sub_fill_calls;
    if (color == RGB15(31, 16, 0)) {
        assert((unsigned int)width >= last_progress_fill_width);
        last_progress_fill_width = (unsigned int)width;
        progress_fill_never_decreased = true;
        ++progress_fill_calls;
    }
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
    char *end;
    unsigned long parsed_percent;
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
    parsed_percent = strtoul(text, &end, 10);
    if (end != text && strcmp(end, "%") == 0) {
        assert(parsed_percent <= 100UL);
        assert(parsed_percent >= last_visible_percent);
        last_visible_percent = (unsigned int)parsed_percent;
        if (parsed_percent == 0UL) saw_zero_percent = true;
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

static void serviceLoading(void *context)
{
    (void)context;
    ++service_calls;
}

static uint32_t readFakeTicks(void *context)
{
    (void)context;
    return fake_microseconds;
}

static void resetObservations(void)
{
    top_dim_calls = 0u;
    sub_dim_calls = 0u;
    sub_clears = 0u;
    sub_fill_calls = 0u;
    progress_fill_calls = 0u;
    last_progress_fill_width = 0u;
    service_calls = 0u;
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
    last_visible_percent = 0u;
    saw_zero_percent = false;
    progress_fill_never_decreased = true;
    top_text_capacity_failure = false;
    top_glyph_load_failure = false;
    sub_text_capacity_failure = false;
    sub_glyph_load_failure = false;
    background_load_succeeds = true;
    injected_preload_calls = 0u;
    frame_begin_calls = 0u;
    fake_microseconds = 0u;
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
    loadingSceneBeginDeferred(language, "Glyph cache", UINT32_MAX,
                              readFakeTicks, waitForVBlank,
                              serviceLoading, NULL);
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

static void assertFastLoadNeverDrawsOrWaits(void)
{
    resetObservations();
    loadingSceneBeginDeferred(LANG_EN, "Title", 100000u,
                              readFakeTicks, waitForVBlank,
                              serviceLoading, NULL);
    fake_microseconds = 90000u;
    loadingSceneReport(3u, 3u, NULL);
    loadingSceneFinish();
    assert(frame_begin_calls == 0u);
    assert(vblank_calls == 0u);
    assert(service_calls == 1u);
    assert(background_load_calls == 0u);
    assert(background_reset_calls == 0u);
}

static void assertSlowLoadBecomesVisibleWithoutProgressVBlanks(void)
{
    unsigned int vblanks_after_initial;

    resetObservations();
    previous_frame_available = true;
    loadingSceneBeginDeferred(LANG_ZH_CN, "Battle", 100000u,
                              readFakeTicks, waitForVBlank,
                              serviceLoading, NULL);
    fake_microseconds = 100001u;
    loadingSceneReport(1u, 41u, NULL);
    assert(frame_begin_calls == 1u);
    assert(vblank_calls == 1u);
    assert(background_load_calls == 1u);
    assert(background_draw_calls == 1u);
    vblanks_after_initial = vblank_calls;

    loadingSceneReport(2u, 41u, NULL);
    loadingSceneReport(3u, 41u, NULL);
    loadingSceneReport(2u, 41u, NULL);
    loadingSceneReport(21u, 41u, NULL);
    loadingSceneReport(41u, 41u, NULL);
    loadingSceneReport(45u, 41u, NULL);
    assert(vblank_calls == vblanks_after_initial);
    assert(last_visible_percent == 100u);
    assert(saw_zero_percent);
    assert(progress_fill_never_decreased);
    assert(progress_fill_calls >= 2u);
    loadingSceneFinish();

    assert(top_heading_draws == 1u);
    assert(sub_heading_draws == 1u);
    assert(top_heading_x == 104 && top_heading_y == 84);
    assert(sub_heading_x == 104 && sub_heading_y == 70);
    assert(top_dim_calls == 1u);
    assert(sub_dim_calls == 1u);
    assert(sub_clears == 0u);
    assert(background_next_calls == 1u);
    assert(background_load_calls == 1u);
    assert(background_draw_calls == 1u);
    assert(background_reset_calls == 1u);
    assert(vblank_calls == 1u);
}

int main(void)
{
    assertFastLoadNeverDrawsOrWaits();
    assertSlowLoadBecomesVisibleWithoutProgressVBlanks();
    assertPreloadFailureRemainsVisible(
        LANG_ZH_CN, GRAPHICS_FONT_PRELOAD_WORKING_SET_TOO_LARGE,
        LOADING_SCENE_FAILURE_TEXT_CAPACITY);
    assertPreloadFailureRemainsVisible(
        LANG_EN, GRAPHICS_FONT_PRELOAD_UPLOAD_ERROR,
        LOADING_SCENE_FAILURE_GLYPH_LOAD);
    return 0;
}
