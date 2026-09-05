#include "loading_scene.h"

#include <stdbool.h>
#include <nds.h>

#include "graphics_service.h"

enum {
    LOADING_MINIMUM_VBLANKS = 12,
    LOADING_TEXT_Y = 84,
    LOADING_ERROR_Y = 116
};

static LoadingSceneVBlankWaiter loading_waiter;
static void *loading_wait_context;
static unsigned int loading_vblanks;
static bool loading_active;
static bool loading_failed;
static LoadingSceneFailure loading_failure;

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

    graphicsBootstrapTextDrawSub(x, LOADING_TEXT_Y, FONT_SCALE_ONE, color,
                                 heading);
}

static void drawInitialFrame(void)
{
    bool preserve_previous = graphicsPreviousFrameAvailable();

    graphicsFrameBegin();
    if (preserve_previous) {
        graphicsTopDim();
    } else {
        graphicsTopFillRect(0, 0, 256, 192, RGB15(0, 0, 0));
    }
    drawLoadingTextTop();
    graphicsFrameEnd();
    if (preserve_previous) {
        graphicsSubDim();
    } else {
        graphicsSubClear(RGB15(0, 0, 0));
    }
    drawLoadingTextSub();
    if (loading_waiter != NULL) {
        loading_waiter(loading_wait_context);
    }
    ++loading_vblanks;
}

void loadingSceneBegin(Language language, const char *item,
                       LoadingSceneVBlankWaiter wait_for_vblank,
                       void *wait_context)
{
    textSetLanguage(language);
    (void)item;
    loading_waiter = wait_for_vblank;
    loading_wait_context = wait_context;
    loading_vblanks = 0u;
    loading_active = true;
    loading_failed = false;
    drawInitialFrame();
}

void loadingSceneReport(unsigned int loaded, unsigned int total,
                        void *context)
{
    (void)loaded;
    (void)total;
    (void)context;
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
    loading_failure = failure == LOADING_SCENE_FAILURE_TEXT_CAPACITY ?
        LOADING_SCENE_FAILURE_TEXT_CAPACITY :
        LOADING_SCENE_FAILURE_GLYPH_LOAD;
    loading_failed = true;
    failure_text = loading_failure == LOADING_SCENE_FAILURE_TEXT_CAPACITY ?
        textGet(TEXT_LOADING_ERROR_TOO_MUCH_TEXT) :
        textGet(TEXT_LOADING_ERROR_GLYPH_LOAD);
    x = centeredTextX(failure_text);
    graphicsFrameBegin();
    graphicsTextDrawTop(x, LOADING_ERROR_Y, FONT_SCALE_ONE, color,
                        failure_text);
    graphicsFrameEnd();
    graphicsBootstrapTextDrawSub(x, LOADING_ERROR_Y, FONT_SCALE_ONE, color,
                                 failure_text);
    if (loading_waiter != NULL) {
        loading_waiter(loading_wait_context);
    }
    ++loading_vblanks;
}

void loadingSceneFinish(void)
{
    if (!loading_active || loading_failed) {
        return;
    }
    while (loading_vblanks < LOADING_MINIMUM_VBLANKS) {
        if (loading_waiter != NULL) {
            loading_waiter(loading_wait_context);
        }
        ++loading_vblanks;
    }
    loading_active = false;
}
