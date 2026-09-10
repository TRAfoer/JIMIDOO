#ifndef LOADING_SCENE_H
#define LOADING_SCENE_H

#include "graphics_service.h"
#include "localization.h"

typedef void (*LoadingSceneVBlankWaiter)(void *context);
typedef void (*LoadingSceneService)(void *context);
typedef uint32_t (*LoadingSceneTickReader)(void *context);

typedef enum LoadingSceneFailure {
    LOADING_SCENE_FAILURE_TEXT_CAPACITY,
    LOADING_SCENE_FAILURE_GLYPH_LOAD
} LoadingSceneFailure;

void loadingSceneBegin(Language language, const char *item,
                       LoadingSceneVBlankWaiter wait_for_vblank,
                       LoadingSceneService service, void *context);
void loadingSceneBeginDeferred(Language language, const char *item,
                               uint32_t threshold_us,
                               LoadingSceneTickReader ticks,
                               LoadingSceneVBlankWaiter wait_for_vblank,
                               LoadingSceneService service, void *context);
void loadingSceneReport(unsigned int loaded, unsigned int total,
                        void *context);
GraphicsFontPreloadStatus loadingScenePreloadFont(
    const FontPreloadRequest *request);
void loadingSceneFail(LoadingSceneFailure failure);
void loadingSceneFinish(void);

#endif
