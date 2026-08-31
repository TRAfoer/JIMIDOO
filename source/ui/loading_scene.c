#include "loading_scene.h"

#include <stdbool.h>
#include <stdio.h>

#include <nds.h>

#include "graphics_service.h"

enum {
    LOADING_PROGRESS_SEGMENTS = 12,
    LOADING_MINIMUM_VBLANKS = 12
};

static const char *loading_item;
static LoadingSceneVBlankWaiter loading_waiter;
static void *loading_wait_context;
static unsigned int loading_vblanks;
static unsigned int loading_segments;
static bool loading_active;
static bool loading_failed;
static LoadingSceneFailure loading_failure;

static void drawBuilding(int x, int y, int width, int height,
                         uint16_t wall, uint16_t window)
{
    int row;
    int column;

    graphicsTopFillRect(x, y, width, height, wall);
    for (row = y + 12; row + 5 < y + height; row += 18) {
        for (column = x + 7; column + 5 < x + width; column += 15) {
            graphicsTopFillRect(column, row, 5, 6, window);
        }
    }
}

static void drawRightFacingCat(void)
{
    uint16_t silhouette = RGB15(2, 2, 4);
    int ear;

    graphicsTopFillRect(145, 115, 48, 20, silhouette);
    graphicsTopFillRect(155, 108, 35, 25, silhouette);
    graphicsTopFillRect(187, 105, 27, 27, silhouette);
    for (ear = 0; ear < 9; ++ear) {
        graphicsTopFillRect(190 + ear, 104 - ear, 10 - ear, 1, silhouette);
        graphicsTopFillRect(204 + ear, 104 - ear, 10 - ear, 1, silhouette);
    }
    graphicsTopFillRect(151, 132, 7, 17, silhouette);
    graphicsTopFillRect(181, 132, 7, 17, silhouette);
    graphicsTopFillRect(211, 114, 8, 5, silhouette);
    graphicsTopFillRect(219, 116, 5, 3, silhouette);
    graphicsTopFillRect(135, 111, 12, 6, silhouette);
    graphicsTopFillRect(128, 105, 9, 7, silhouette);
    graphicsTopFillRect(123, 99, 7, 8, silhouette);
    graphicsTopFillRect(119, 93, 5, 8, silhouette);
    graphicsTopFillRect(205, 112, 3, 2, RGB15(31, 20, 5));
}

static void drawTopAlley(void)
{
    uint16_t ink = RGB15(2, 2, 4);

    graphicsFrameBegin();
    graphicsTopFillGradient(RGB15(3, 4, 10), RGB15(7, 5, 10),
                            RGB15(16, 8, 4), RGB15(7, 7, 15));
    drawBuilding(0, 24, 57, 142, RGB15(4, 4, 8), RGB15(24, 14, 4));
    drawBuilding(204, 10, 52, 156, RGB15(5, 4, 8), RGB15(26, 16, 5));
    graphicsTopFillRect(57, 127, 147, 65, RGB15(5, 5, 8));
    graphicsTopFillRect(0, 166, 256, 26, ink);
    graphicsTopFillRect(58, 128, 3, 64, RGB15(18, 11, 5));
    graphicsTopFillRect(200, 128, 3, 64, RGB15(18, 11, 5));
    drawRightFacingCat();
    graphicsFrameEnd();
}

static void drawSubProgress(void)
{
    const char *heading = textGet(TEXT_LOADING_HEADING);
    const char *failure_text = loading_failure ==
            LOADING_SCENE_FAILURE_TEXT_CAPACITY ?
        textGet(TEXT_LOADING_ERROR_TOO_MUCH_TEXT) :
        textGet(TEXT_LOADING_ERROR_GLYPH_LOAD);
    char item_line[96];
    unsigned int segment;
    uint16_t cream = RGB15(31, 29, 23);
    uint16_t gold = RGB15(31, 20, 5);

    snprintf(item_line, sizeof(item_line), "%s: %s",
             textGet(TEXT_LOADING_CURRENT_ITEM),
             loading_item == NULL ? "-" : loading_item);
    graphicsSubClear(RGB15(3, 3, 7));
    graphicsSubFillRect(10, 18, 236, 156, RGB15(8, 6, 12));
    graphicsSubFillRect(10, 18, 236, 3, gold);
    graphicsBootstrapTextDrawSub(20, 45, FONT_SCALE_HALF, cream, heading);
    if (loading_failed) {
        graphicsBootstrapTextDrawSub(20, 91, FONT_SCALE_HALF, gold,
                                     failure_text);
        return;
    }
    graphicsBootstrapTextDrawSub(20, 91, FONT_SCALE_HALF, gold, item_line);
    graphicsSubFillRect(17, 137, 222, 24, RGB15(2, 2, 5));
    for (segment = 0u; segment < loading_segments; ++segment) {
        graphicsSubFillRect(21 + (int)segment * 18, 142, 14, 14, gold);
    }
}

static void drawAndWait(void)
{
    drawTopAlley();
    drawSubProgress();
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
    loading_item = item;
    loading_waiter = wait_for_vblank;
    loading_wait_context = wait_context;
    loading_vblanks = 0u;
    loading_segments = 0u;
    loading_active = true;
    loading_failed = false;
    drawAndWait();
}

void loadingSceneReport(unsigned int loaded, unsigned int total,
                        void *context)
{
    unsigned int segments;

    (void)context;
    if (!loading_active || loading_failed || total == 0u) {
        return;
    }
    if (loaded > total) {
        loaded = total;
    }
    segments = loaded * LOADING_PROGRESS_SEGMENTS / total;
    if (segments > loading_segments) {
        loading_segments = segments;
        drawAndWait();
    }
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
    if (!loading_active || loading_failed) {
        return;
    }
    loading_failure = failure == LOADING_SCENE_FAILURE_TEXT_CAPACITY ?
        LOADING_SCENE_FAILURE_TEXT_CAPACITY :
        LOADING_SCENE_FAILURE_GLYPH_LOAD;
    loading_failed = true;
    drawAndWait();
}

void loadingSceneFinish(void)
{
    if (!loading_active || loading_failed) {
        return;
    }
    loading_segments = LOADING_PROGRESS_SEGMENTS;
    drawAndWait();
    while (loading_vblanks < LOADING_MINIMUM_VBLANKS) {
        if (loading_waiter != NULL) {
            loading_waiter(loading_wait_context);
        }
        ++loading_vblanks;
    }
    loading_active = false;
}
