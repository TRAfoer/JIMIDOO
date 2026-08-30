#ifndef LOADING_SCENE_H
#define LOADING_SCENE_H

#include "localization.h"

typedef void (*LoadingSceneVBlankWaiter)(void *context);

void loadingSceneBegin(Language language, const char *item,
                       LoadingSceneVBlankWaiter wait_for_vblank,
                       void *wait_context);
void loadingSceneReport(unsigned int loaded, unsigned int total,
                        void *context);
void loadingSceneFinish(void);

#endif
