#ifndef SCENE_FONT_MANIFEST_H
#define SCENE_FONT_MANIFEST_H

#include <stdbool.h>

#include "font_cache.h"
#include "localization.h"

typedef enum SceneId {
    SCENE_TITLE,
    SCENE_CAT_SELECTOR,
    SCENE_CRISIS_SELECTOR,
    SCENE_PREBATTLE_OVERVIEW,
    SCENE_PREBATTLE_PLAYER_BUFFS,
    SCENE_PREBATTLE_ENEMY_GROWTH,
    SCENE_BATTLE,
    SCENE_REWARD,
    SCENE_DEBUG,
    SCENE_COUNT
} SceneId;

typedef struct SceneFontContext {
    CatId player_cat;
    CatId enemy_cat;
    bool save_warning;
    bool audio_muted;
    bool debug_battle;
} SceneFontContext;

bool sceneFontManifestBuild(SceneId scene, Language language,
                            const SceneFontContext *context,
                            FontPreloadRequest *request);

#endif
