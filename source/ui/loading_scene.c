#include "loading_scene.h"

#include <stdbool.h>
#include <nds.h>
#include <stdio.h>

#include "graphics_service.h"

enum {
    LOADING_TEXT_Y = 84,
    LOADING_SUB_TEXT_Y = 70,
    LOADING_PERCENT_Y = 96,
    LOADING_BAR_X = 40,
    LOADING_BAR_Y = 118,
    LOADING_BAR_WIDTH = 176,
    LOADING_BAR_HEIGHT = 8,
    LOADING_TOP_ERROR_Y = 116,
    LOADING_SUB_ERROR_Y = 142
};

static LoadingSceneVBlankWaiter loading_waiter;
static LoadingSceneService loading_service;
static LoadingSceneTickReader loading_ticks;
static void *loading_context;
static uint32_t loading_start_ticks;
static uint32_t loading_threshold_us;
static unsigned int loading_highest_percent;
static unsigned int loading_drawn_bucket;
static bool loading_active;
static bool loading_failed;
static bool loading_visible;
static bool loading_background_loaded;
static LoadingSceneFailure loading_failure;
static uint32_t loading_background_state = UINT32_C(0x4C6F6164);

static int centeredTextX(const char *text)
{
    int width = fontTextWidth(text, FONT_SCALE_ONE);

    return width < 256 ? (256 - width) / 2 : 0;
}

static void drawLoadingTextTop(void)
{
    const char *heading = textGet(TEXT_LOADING_HEADING);
    int x = centeredTextX(heading);
    uint16_t color = RGB15(31, 31, 31);

    graphicsTextDrawTop(x, LOADING_TEXT_Y, FONT_SCALE_ONE, color, heading);
}

static void drawLoadingTextSub(void)
{
    const char *heading = textGet(TEXT_LOADING_HEADING);
    int x = centeredTextX(heading);
    uint16_t color = RGB15(31, 31, 31);

    graphicsBootstrapTextDrawSub(x, LOADING_SUB_TEXT_Y, FONT_SCALE_ONE, color,
                                 heading);
}

static void drawProgressSub(unsigned int percent)
{
    char text[5];
    int x;
    int inner_width = LOADING_BAR_WIDTH - 2;
    int fill_width = (int)(((uint64_t)inner_width * percent) / 100U);

    (void)snprintf(text, sizeof(text), "%u%%", percent);
    graphicsSubFillRect(88, LOADING_PERCENT_Y - 2, 80, 18,
                        RGB15(2, 2, 2));
    x = centeredTextX(text);
    graphicsBootstrapTextDrawSub(x, LOADING_PERCENT_Y, FONT_SCALE_ONE,
                                 RGB15(31, 31, 31), text);
    graphicsSubFillRect(LOADING_BAR_X, LOADING_BAR_Y, LOADING_BAR_WIDTH,
                        LOADING_BAR_HEIGHT, RGB15(31, 31, 31));
    graphicsSubFillRect(LOADING_BAR_X + 1, LOADING_BAR_Y + 1, inner_width,
                        LOADING_BAR_HEIGHT - 2, RGB15(2, 2, 2));
    if (fill_width > 0) {
        graphicsSubFillRect(LOADING_BAR_X + 1, LOADING_BAR_Y + 1, fill_width,
                            LOADING_BAR_HEIGHT - 2, RGB15(31, 16, 0));
    }
}

static void serviceLoading(void)
{
    if (loading_service != NULL) loading_service(loading_context);
}

static void waitLoadingFrame(void)
{
    if (loading_waiter != NULL) loading_waiter(loading_context);
    serviceLoading();
}

static void drawInitialFrame(void)
{
    bool preserve_previous = graphicsPreviousFrameAvailable();
    BattleBackgroundId background = battleBackgroundNext(
        &loading_background_state, UINT32_C(0x696E6721));

    loading_background_loaded = battleBackgroundLoad(background);

    graphicsFrameBegin();
    if (loading_background_loaded) {
        battleBackgroundDraw();
    } else {
        graphicsTopFillRect(0, 0, 256, 192, RGB15(0, 0, 0));
    }
    graphicsTopDim();
    drawLoadingTextTop();
    graphicsFrameEnd();
    if (preserve_previous) {
        graphicsSubDim();
    } else {
        graphicsSubClear(RGB15(0, 0, 0));
    }
    drawLoadingTextSub();
    drawProgressSub(0U);
    waitLoadingFrame();
}

static void showLoadingIfReady(bool force)
{
    bool threshold_reached = loading_threshold_us == 0U;

    if (!loading_active || loading_visible) return;
    if (!threshold_reached && loading_ticks != NULL) {
        threshold_reached =
            loading_ticks(loading_context) - loading_start_ticks >=
            loading_threshold_us;
    }
    if (!force && !threshold_reached) return;
    drawInitialFrame();
    loading_visible = true;
}

void loadingSceneBegin(Language language, const char *item,
                       LoadingSceneVBlankWaiter wait_for_vblank,
                       LoadingSceneService service, void *context)
{
    loadingSceneBeginDeferred(language, item, 0U, NULL, wait_for_vblank,
                              service, context);
}

void loadingSceneBeginDeferred(Language language, const char *item,
                               uint32_t threshold_us,
                               LoadingSceneTickReader ticks,
                               LoadingSceneVBlankWaiter wait_for_vblank,
                               LoadingSceneService service, void *context)
{
    textSetLanguage(language);
    (void)item;
    loading_waiter = wait_for_vblank;
    loading_service = service;
    loading_ticks = ticks;
    loading_context = context;
    loading_start_ticks = ticks != NULL ? ticks(context) : 0U;
    loading_threshold_us = threshold_us;
    loading_highest_percent = 0u;
    loading_drawn_bucket = 0u;
    loading_active = true;
    loading_failed = false;
    loading_visible = false;
    loading_background_loaded = false;
}

void loadingSceneReport(unsigned int loaded, unsigned int total,
                        void *context)
{
    unsigned int percent;
    unsigned int bucket;

    (void)context;
    if (!loading_active) return;
    serviceLoading();
    if (loading_failed) return;
    percent = total == 0U ? 0U : loaded >= total ? 100U :
        (unsigned int)(((uint64_t)loaded * 100U) / total);
    if (percent < loading_highest_percent) percent = loading_highest_percent;
    loading_highest_percent = percent;
    showLoadingIfReady(false);
    if (!loading_visible) return;
    bucket = percent == 100U ? 100U : (percent / 5U) * 5U;
    if (bucket <= loading_drawn_bucket) return;
    loading_drawn_bucket = bucket;
    drawProgressSub(percent);
}

GraphicsFontPreloadStatus loadingScenePreloadFont(
    const FontPreloadRequest *request)
{
    GraphicsFontPreloadStatus status =
        graphicsFontPreload(request, loadingSceneReport, NULL);

    if (status != GRAPHICS_FONT_PRELOAD_OK) {
        loadingSceneFail(
            status == GRAPHICS_FONT_PRELOAD_WORKING_SET_TOO_LARGE ?
                LOADING_SCENE_FAILURE_TEXT_CAPACITY :
                LOADING_SCENE_FAILURE_GLYPH_LOAD);
    }
    return status;
}

void loadingSceneFail(LoadingSceneFailure failure)
{
    const char *failure_text;
    int x;
    uint16_t color = RGB15(31, 20, 5);

    if (!loading_active || loading_failed) {
        return;
    }
    showLoadingIfReady(true);
    loading_failure = failure == LOADING_SCENE_FAILURE_TEXT_CAPACITY ?
        LOADING_SCENE_FAILURE_TEXT_CAPACITY :
        LOADING_SCENE_FAILURE_GLYPH_LOAD;
    loading_failed = true;
    failure_text = loading_failure == LOADING_SCENE_FAILURE_TEXT_CAPACITY ?
        textGet(TEXT_LOADING_ERROR_TOO_MUCH_TEXT) :
        textGet(TEXT_LOADING_ERROR_GLYPH_LOAD);
    x = centeredTextX(failure_text);
    graphicsFrameBegin();
    graphicsTextDrawTop(x, LOADING_TOP_ERROR_Y, FONT_SCALE_ONE, color,
                        failure_text);
    graphicsFrameEnd();
    graphicsBootstrapTextDrawSub(x, LOADING_SUB_ERROR_Y, FONT_SCALE_ONE, color,
                                 failure_text);
    waitLoadingFrame();
}

void loadingSceneFinish(void)
{
    if (!loading_active || loading_failed) {
        return;
    }
    if (loading_visible && loading_background_loaded) {
        battleBackgroundReset();
        loading_background_loaded = false;
    }
    loading_active = false;
}
